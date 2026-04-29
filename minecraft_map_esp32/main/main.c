/**
 * @file main.c
 * @brief Test LCD con diagnóstico de colores RGB vs BGR
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "nvs_flash.h"

#include "board_config.h"
#include "lcd_driver.h"

static const char *TAG = "MAIN";

static uint16_t *framebuffer = NULL;

// =============================================================================
// Color conversion helpers
// =============================================================================

// RGB565 normal: RRRRR GGGGGG BBBBB
static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

// BGR565 (R y B intercambiados): BBBBB GGGGGG RRRRR
static inline uint16_t bgr565(uint8_t r, uint8_t g, uint8_t b)
{
    return ((b >> 3) << 11) | ((g >> 2) << 5) | (r >> 3);
}

// Seleccionar cuál usar (cambiar esto para probar)
#define USE_BGR  0

#if USE_BGR
    #define COLOR(r,g,b)  bgr565(r,g,b)
    #define COLOR_FORMAT  "BGR565"
#else
    #define COLOR(r,g,b)  rgb565(r,g,b)
    #define COLOR_FORMAT  "RGB565"
#endif

// Colores pre-calculados
#define C_BLACK     COLOR(0, 0, 0)
#define C_WHITE     COLOR(255, 255, 255)
#define C_RED       COLOR(255, 0, 0)
#define C_GREEN     COLOR(0, 255, 0)
#define C_BLUE      COLOR(0, 0, 255)
#define C_YELLOW    COLOR(255, 255, 0)
#define C_CYAN      COLOR(0, 255, 255)
#define C_MAGENTA   COLOR(255, 0, 255)

// =============================================================================
// Test functions
// =============================================================================

static void fill_color(uint16_t color)
{
    for (int i = 0; i < LCD_H_RES * LCD_V_RES; i++) {
        framebuffer[i] = color;
    }
    lcd_refresh();
}

static void show_color_bars(void)
{
    ESP_LOGI(TAG, "Showing color bars...");
    
    // 8 barras verticales: Negro, Blanco, Rojo, Verde, Azul, Amarillo, Cyan, Magenta
    uint16_t colors[] = {C_BLACK, C_WHITE, C_RED, C_GREEN, C_BLUE, C_YELLOW, C_CYAN, C_MAGENTA};
    const char *names[] = {"BLACK", "WHITE", "RED", "GREEN", "BLUE", "YELLOW", "CYAN", "MAGENTA"};
    int bar_width = LCD_H_RES / 8;
    
    for (int y = 0; y < LCD_V_RES; y++) {
        for (int x = 0; x < LCD_H_RES; x++) {
            int bar = x / bar_width;
            if (bar > 7) bar = 7;
            framebuffer[y * LCD_H_RES + x] = colors[bar];
        }
    }
    
    lcd_refresh();
    
    ESP_LOGI(TAG, "Color bars (left to right):");
    for (int i = 0; i < 8; i++) {
        ESP_LOGI(TAG, "  Bar %d: %s", i, names[i]);
    }
}

static void show_test_quadrants(void)
{
    ESP_LOGI(TAG, "Showing quadrant test...");
    ESP_LOGI(TAG, "  Top-Left: RED");
    ESP_LOGI(TAG, "  Top-Right: GREEN");
    ESP_LOGI(TAG, "  Bottom-Left: BLUE");
    ESP_LOGI(TAG, "  Bottom-Right: WHITE");
    
    for (int y = 0; y < LCD_V_RES; y++) {
        for (int x = 0; x < LCD_H_RES; x++) {
            uint16_t color;
            
            if (y < LCD_V_RES / 2) {
                color = (x < LCD_H_RES / 2) ? C_RED : C_GREEN;
            } else {
                color = (x < LCD_H_RES / 2) ? C_BLUE : C_WHITE;
            }
            
            framebuffer[y * LCD_H_RES + x] = color;
        }
    }
    
    lcd_refresh();
}

static void show_gradient_test(void)
{
    ESP_LOGI(TAG, "Showing gradient test (R horizontal, G vertical, B diagonal)...");
    
    for (int y = 0; y < LCD_V_RES; y++) {
        for (int x = 0; x < LCD_H_RES; x++) {
            uint8_t r = (x * 255) / LCD_H_RES;
            uint8_t g = (y * 255) / LCD_V_RES;
            uint8_t b = ((x + y) * 255) / (LCD_H_RES + LCD_V_RES);
            
            framebuffer[y * LCD_H_RES + x] = COLOR(r, g, b);
        }
    }
    
    lcd_refresh();
}

// =============================================================================
// Main
// =============================================================================

void app_main(void)
{
    vTaskDelay(pdMS_TO_TICKS(6000));
    
    printf("=== BOOT ===\n");
    
    ESP_LOGI(TAG, "===========================================");
    ESP_LOGI(TAG, "  LCD Color Test - %s mode", COLOR_FORMAT);
    ESP_LOGI(TAG, "===========================================");
    
    ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "Free PSRAM: %lu bytes", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    
    nvs_flash_init();
    
    // Allocate framebuffer
    framebuffer = heap_caps_malloc(LCD_H_RES * LCD_V_RES * sizeof(uint16_t),
                                    MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA);
    if (!framebuffer) {
        ESP_LOGE(TAG, "Failed to allocate framebuffer");
        return;
    }
    
    memset(framebuffer, 0, LCD_H_RES * LCD_V_RES * sizeof(uint16_t));
    
    // Initialize LCD
    ESP_LOGI(TAG, "Initializing LCD...");
    esp_err_t ret = lcd_init(framebuffer);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "LCD init failed");
        return;
    }
    
    ESP_LOGI(TAG, "=== STARTING COLOR TESTS ===");
    ESP_LOGI(TAG, "Using %s color format", COLOR_FORMAT);
    ESP_LOGI(TAG, "If colors are wrong, change USE_BGR in code\n");
    
    // Test individual colors
    ESP_LOGI(TAG, "--- SOLID RED ---");
    fill_color(C_RED);
    vTaskDelay(pdMS_TO_TICKS(6000));
    
    ESP_LOGI(TAG, "--- SOLID GREEN ---");
    fill_color(C_GREEN);
    vTaskDelay(pdMS_TO_TICKS(6000));
    
    ESP_LOGI(TAG, "--- SOLID BLUE ---");
    fill_color(C_BLUE);
    vTaskDelay(pdMS_TO_TICKS(6000));
    
    ESP_LOGI(TAG, "--- SOLID WHITE ---");
    fill_color(C_WHITE);
    vTaskDelay(pdMS_TO_TICKS(6000));
    
    ESP_LOGI(TAG, "--- SOLID BLACK ---");
    fill_color(C_BLACK);
    vTaskDelay(pdMS_TO_TICKS(6000));
    
    // Color bars
    show_color_bars();
    vTaskDelay(pdMS_TO_TICKS(10000));
    
    // Quadrant test
    show_test_quadrants();
    vTaskDelay(pdMS_TO_TICKS(4000));
    
    // Gradient
    show_gradient_test();
    vTaskDelay(pdMS_TO_TICKS(4000));
    
    ESP_LOGI(TAG, "=== TESTS COMPLETE ===");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "PREGUNTA: ¿Los colores se ven correctos?");
    ESP_LOGI(TAG, "- Rojo debería verse ROJO");
    ESP_LOGI(TAG, "- Verde debería verse VERDE");
    ESP_LOGI(TAG, "- Azul debería verse AZUL");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Si los colores están intercambiados:");
    ESP_LOGI(TAG, "- Cambiar USE_BGR de 1 a 0 (o viceversa)");
    
    // Loop
    int phase = 0;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5000));
        
        phase = (phase + 1) % 3;
        switch (phase) {
            case 0: show_color_bars(); break;
            case 1: show_test_quadrants(); break;
            case 2: show_gradient_test(); break;
        }
    }
}