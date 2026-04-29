/**
 * @file main.c
 * @brief Minecraft Map Generator for ESP32-S3-Touch-LCD-4 V2
 * 
 * Genera mapas estilo Minecraft desde tiles de OpenStreetMap
 */

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "nvs_flash.h"

#include "board_config.h"
#include "lcd_driver.h"
#include "wifi_manager.h"
#include "tile_fetcher.h"
#include "minecraft_processor.h"

static const char *TAG = "MAIN";

// Framebuffer en PSRAM
static uint16_t *framebuffer = NULL;

// Work buffer para tiles (512x512 RGB888)
static uint8_t *work_buffer = NULL;
#define WORK_BUFFER_SIZE    (512 * 512 * 3)

// =============================================================================
// Memory Allocation
// =============================================================================

static bool allocate_buffers(void)
{
    // Framebuffer: 480x480 RGB565 = 460800 bytes
    framebuffer = heap_caps_malloc(LCD_H_RES * LCD_V_RES * sizeof(uint16_t),
                                    MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA);
    if (!framebuffer) {
        ESP_LOGE(TAG, "Failed to allocate framebuffer");
        return false;
    }
    ESP_LOGI(TAG, "Framebuffer allocated: %d bytes in PSRAM",
             LCD_H_RES * LCD_V_RES * (int)sizeof(uint16_t));
    
    // Work buffer: 512x512 RGB888 = 786432 bytes
    work_buffer = heap_caps_malloc(WORK_BUFFER_SIZE, MALLOC_CAP_SPIRAM);
    if (!work_buffer) {
        ESP_LOGE(TAG, "Failed to allocate work buffer");
        return false;
    }
    ESP_LOGI(TAG, "Work buffer allocated: %d bytes in PSRAM", WORK_BUFFER_SIZE);
    
    return true;
}

// =============================================================================
// Map Generation
// =============================================================================

static void generate_minecraft_map(float lat, float lon, int zoom)
{
    ESP_LOGI(TAG, "Generating map for (%.4f, %.4f) zoom=%d", lat, lon, zoom);
    
    // Get center tile coordinates
    int tile_x, tile_y;
    lat_lon_to_tile(lat, lon, zoom, &tile_x, &tile_y);
    ESP_LOGI(TAG, "Center tile: (%d, %d)", tile_x, tile_y);
    
    // Step 1: Download tiles
    ESP_LOGI(TAG, "[1/4] Downloading tiles...");
    esp_err_t ret = fetch_tiles_grid(lat, lon, zoom, work_buffer, WORK_BUFFER_SIZE);
    
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Some tiles failed to download, continuing with available data");
    }
    
    // Step 2: Pixelize (reduce to block size)
    ESP_LOGI(TAG, "[2/4] Pixelizing...");
    pixelize_image(work_buffer, 512, 512, 8);
    
    // Step 3: Apply Minecraft palette
    ESP_LOGI(TAG, "[3/4] Applying Minecraft palette...");
    apply_minecraft_palette(work_buffer, 512, 512);
    
    // Step 4: Render to framebuffer
    ESP_LOGI(TAG, "[4/4] Rendering to framebuffer...");
    render_to_framebuffer(work_buffer, 512, 512, framebuffer, LCD_H_RES, LCD_V_RES);
    
    // Update LCD
    lcd_refresh();
    
    ESP_LOGI(TAG, "Map generation complete!");
}

// =============================================================================
// Test pattern (para verificar LCD)
// =============================================================================

static void show_test_pattern(void)
{
    ESP_LOGI(TAG, "Showing test pattern...");
    
    // Dividir pantalla en 4 cuadrantes de colores
    for (int y = 0; y < LCD_V_RES; y++) {
        for (int x = 0; x < LCD_H_RES; x++) {
            uint16_t color;
            
            if (y < LCD_V_RES / 2) {
                if (x < LCD_H_RES / 2) {
                    color = 0xF800;  // Rojo
                } else {
                    color = 0x07E0;  // Verde
                }
            } else {
                if (x < LCD_H_RES / 2) {
                    color = 0x001F;  // Azul
                } else {
                    color = 0xFFFF;  // Blanco
                }
            }
            
            framebuffer[y * LCD_H_RES + x] = color;
        }
    }
    
    lcd_refresh();
    ESP_LOGI(TAG, "Test pattern displayed");
}

// =============================================================================
// Main
// =============================================================================

void app_main(void)
{
    // Delay for USB CDC to stabilize
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    printf("=== BOOT ===\n");
    
    ESP_LOGI(TAG, "===========================================");
    ESP_LOGI(TAG, "  Minecraft Map Generator");
    ESP_LOGI(TAG, "  ESP32-S3-Touch-LCD-4 V2 (Waveshare)");
    ESP_LOGI(TAG, "===========================================");
    
    // Show memory info
    ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "Free PSRAM: %lu bytes", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // Initialize Minecraft palette LUT
    init_minecraft_palette();
    
    // Allocate buffers
    if (!allocate_buffers()) {
        ESP_LOGE(TAG, "Failed to allocate buffers");
        return;
    }
    
    // Clear framebuffer
    memset(framebuffer, 0, LCD_H_RES * LCD_V_RES * sizeof(uint16_t));
    
    // Initialize LCD
    ESP_LOGI(TAG, "Initializing LCD...");
    ret = lcd_init(framebuffer);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "LCD initialization failed");
        return;
    }
    
    // Show test pattern to verify LCD works
    show_test_pattern();
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    // Connect to WiFi
    ESP_LOGI(TAG, "Connecting to WiFi...");
    ret = wifi_init_sta();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi connection failed");
        // Continue anyway to show test pattern
    } else {
        ESP_LOGI(TAG, "WiFi connected!");
        
        // Generate initial map
        generate_minecraft_map(DEFAULT_LAT, DEFAULT_LON, DEFAULT_ZOOM);
    }
    
    // Main loop
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        
        // Could add touch handling here to pan/zoom
        ESP_LOGI(TAG, "Heap: %lu, PSRAM: %lu",
                 esp_get_free_heap_size(),
                 heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    }
}
