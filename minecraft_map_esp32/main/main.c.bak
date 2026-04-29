/**
 * @file main.c
 * @brief Minecraft Map Generator for ESP32-S3-Touch-LCD-4
 * 
 * Pipeline:
 * 1. Initialize hardware (LCD, WiFi, I2C)
 * 2. Download tiles from OpenTopoMap
 * 3. Decode PNG tiles
 * 4. Pixelize and apply Minecraft palette
 * 5. Render to framebuffer with pointer
 * 6. Display on LCD via DMA
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "nvs_flash.h"

#include "driver/i2c.h"

#include "board_config.h"
#include "wifi_manager.h"
#include "lcd_driver.h"
#include "tile_fetcher.h"
#include "minecraft_processor.h"

static const char *TAG = "MAIN";

// Framebuffer in PSRAM
static uint16_t *framebuffer = NULL;

/**
 * @brief Allocate framebuffer in PSRAM
 */
static esp_err_t allocate_framebuffer(void)
{
    size_t fb_size = LCD_H_RES * LCD_V_RES * sizeof(uint16_t);
    
    framebuffer = (uint16_t *)heap_caps_malloc(fb_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (framebuffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate framebuffer (%d bytes)", fb_size);
        return ESP_ERR_NO_MEM;
    }
    
    ESP_LOGI(TAG, "Framebuffer allocated: %d bytes in PSRAM", fb_size);
    
    // Clear to gray
    memset(framebuffer, 0x84, fb_size);
    
    return ESP_OK;
}

/**
 * @brief Generate and display Minecraft-style map
 */
static esp_err_t generate_minecraft_map(float latitude, float longitude, int zoom)
{
    esp_err_t ret;
    
    ESP_LOGI(TAG, "Generating map for (%.4f, %.4f) zoom=%d", latitude, longitude, zoom);
    
    // Step 1: Calculate tile coordinates
    int tile_x, tile_y;
    lat_lon_to_tile(latitude, longitude, zoom, &tile_x, &tile_y);
    ESP_LOGI(TAG, "Center tile: (%d, %d)", tile_x, tile_y);
    
    // Step 2: Allocate work buffer for tiles (2x2 = 512x512 RGB888)
    size_t work_buffer_size = (TILE_SIZE * TILES_NEEDED) * (TILE_SIZE * TILES_NEEDED) * 3;
    uint8_t *work_buffer = heap_caps_malloc(work_buffer_size, MALLOC_CAP_SPIRAM);
    if (work_buffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate work buffer");
        return ESP_ERR_NO_MEM;
    }
    memset(work_buffer, 128, work_buffer_size); // Gray background
    
    // Step 3: Download and decode tiles
    ESP_LOGI(TAG, "[1/4] Downloading tiles...");
    for (int ty = 0; ty < TILES_NEEDED; ty++) {
        for (int tx = 0; tx < TILES_NEEDED; tx++) {
            int curr_tile_x = tile_x + tx;
            int curr_tile_y = tile_y + ty;
            
            // Calculate position in work buffer
            int offset_x = tx * TILE_SIZE;
            int offset_y = ty * TILE_SIZE;
            
            ret = fetch_and_decode_tile(
                zoom, curr_tile_x, curr_tile_y,
                work_buffer, 
                TILE_SIZE * TILES_NEEDED,  // stride
                offset_x, offset_y
            );
            
            if (ret != ESP_OK) {
                ESP_LOGW(TAG, "Failed to fetch tile (%d, %d)", curr_tile_x, curr_tile_y);
                // Continue with gray tile
            }
        }
    }
    
    // Step 4: Pixelize (reduce resolution to get blocky look)
    ESP_LOGI(TAG, "[2/4] Pixelizing...");
    int block_size = 8; // Each 8x8 pixel block becomes one "Minecraft block"
    pixelize_image(work_buffer, TILE_SIZE * TILES_NEEDED, TILE_SIZE * TILES_NEEDED, block_size);
    
    // Step 5: Apply Minecraft palette
    ESP_LOGI(TAG, "[3/4] Applying Minecraft palette...");
    apply_minecraft_palette(work_buffer, TILE_SIZE * TILES_NEEDED, TILE_SIZE * TILES_NEEDED);
    
    // Step 6: Crop center 480x480 and convert to RGB565, add pointer
    ESP_LOGI(TAG, "[4/4] Rendering to framebuffer...");
    int crop_offset = (TILE_SIZE * TILES_NEEDED - LCD_H_RES) / 2; // (512-480)/2 = 16
    
    render_to_framebuffer(
        work_buffer,
        TILE_SIZE * TILES_NEEDED,   // source width
        TILE_SIZE * TILES_NEEDED,   // source height
        crop_offset, crop_offset,   // crop offset
        framebuffer,
        LCD_H_RES, LCD_V_RES,
        true                        // show pointer
    );
    
    // Step 7: Update LCD
    lcd_draw_bitmap(0, 0, LCD_H_RES, LCD_V_RES, framebuffer);
    
    // Cleanup
    heap_caps_free(work_buffer);
    
    ESP_LOGI(TAG, "Map generation complete!");
    return ESP_OK;
}

/**
 * @brief Main application entry point
 
*/
void app_main(void)
{
    // Delay para que USB CDC se estabilice
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    printf("=== BOOT ===\n");
    fflush(stdout);
    
    ESP_LOGI(TAG, "===========================================");   
    
    esp_err_t ret;
    
    ESP_LOGI(TAG, "===========================================");
    ESP_LOGI(TAG, "  Minecraft Map Generator");
    ESP_LOGI(TAG, "  ESP32-S3-Touch-LCD-4 (Waveshare)");
    ESP_LOGI(TAG, "===========================================");
    
    // Print memory info
    ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "Free PSRAM: %lu bytes", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    
    // Initialize NVS (required for WiFi)
    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // Initialize framebuffer
    ret = allocate_framebuffer();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to allocate framebuffer");
        return;
    }
    
    // Initialize LCD
    ESP_LOGI(TAG, "Initializing LCD...");
    ret = lcd_init(framebuffer);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "LCD initialization failed");
        return;
    }
    
    // Show "Connecting..." on LCD
    lcd_fill_color(0x0000); // Black
    lcd_draw_text(160, 220, "Connecting to WiFi...", 0xFFFF);
    
    // Initialize WiFi
    ESP_LOGI(TAG, "Connecting to WiFi...");
    ret = wifi_init_sta(WIFI_SSID, WIFI_PASSWORD);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi connection failed");
        lcd_fill_color(0xF800); // Red
        lcd_draw_text(120, 220, "WiFi connection failed!", 0xFFFF);
        return;
    }
    
    ESP_LOGI(TAG, "WiFi connected!");
    lcd_fill_color(0x07E0); // Green
    lcd_draw_text(180, 220, "Connected!", 0x0000);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    // Generate initial map
    ret = generate_minecraft_map(DEFAULT_LAT, DEFAULT_LON, DEFAULT_ZOOM);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Map generation failed");
    }
    
    // Main loop - could add touch handling here for navigation
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        // TODO: Add touch handling for:
        // - Pan map (drag)
        // - Change zoom (pinch or buttons)
        // - Enter new coordinates
    }
}

/**
void app_main(void)
{
    vTaskDelay(pdMS_TO_TICKS(2000));
    printf("=== I2C SCANNER ===\n");
    
    // Init I2C
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = GPIO_NUM_15,  // era GPIO_NUM_8
        .scl_io_num = GPIO_NUM_7,   // era GPIO_NUM_9
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000,
    };
    i2c_param_config(I2C_NUM_0, &conf);
    i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0);
    
    printf("Scanning I2C bus on GPIO15(SDA) GPIO7(SCL)...\n");
    
    for (uint8_t addr = 1; addr < 127; addr++) {
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
        i2c_master_stop(cmd);
        esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(50));
        i2c_cmd_link_delete(cmd);
        
        if (ret == ESP_OK) {
            printf("Found device at 0x%02X\n", addr);
        }
    }
    
    printf("Scan complete.\n");
    
    while(1) { vTaskDelay(pdMS_TO_TICKS(1000)); }
}
*/