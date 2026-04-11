/**
 * @file lcd_driver.c
 * @brief LCD driver for ST7701 via RGB interface
 * 
 * This driver handles:
 * - TCA9554 I/O expander for LCD control signals (reset, backlight, CS)
 * - ST7701 initialization via 3-wire SPI
 * - RGB interface configuration with ESP32-S3 LCD peripheral
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

#include "lcd_driver.h"
#include "board_config.h"

static const char *TAG = "LCD";

// LCD panel handle
static esp_lcd_panel_handle_t panel_handle = NULL;
static uint16_t *lcd_framebuffer = NULL;

// TCA9554 current output state
// Bit 6 (EXIO6) = BEE_EN - debe estar en LOW para apagar buzzer
static uint8_t tca9554_output_state = 0x00;  // Todo en LOW inicialmente


// Simple 8x8 font for text display
static const uint8_t font8x8_basic[96][8] __attribute__((unused)) = {
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // space
    { 0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00 },  // !
    { 0x36, 0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // "
    // ... (abbreviated - in real implementation include full font)
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // placeholder
};

// =============================================================================
// TCA9554 I/O Expander Functions
// =============================================================================

static esp_err_t tca9554_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C0_SDA_PIN,
        .scl_io_num = I2C0_SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C0_FREQ_HZ,
    };
    
    esp_err_t ret = i2c_param_config(I2C_NUM_0, &conf);
    if (ret != ESP_OK) return ret;
    
    ret = i2c_driver_install(I2C_NUM_0, conf.mode, 0, 0, 0);
    if (ret != ESP_OK) return ret;
    
    // Configure all pins as outputs (register 3 = configuration)
    uint8_t data[2] = {0x03, 0x00};  // All pins as outputs
    ret = i2c_master_write_to_device(I2C_NUM_0, TCA9554_ADDR, data, 2, pdMS_TO_TICKS(100));
    
    return ret;
}

static esp_err_t tca9554_write(uint8_t value)
{
    uint8_t data[2] = {0x01, value};  // Register 1 = output
    tca9554_output_state = value;
    return i2c_master_write_to_device(I2C_NUM_0, TCA9554_ADDR, data, 2, pdMS_TO_TICKS(100));
}

static esp_err_t tca9554_set_pin(uint8_t pin_mask, bool high)
{
    if (high) {
        tca9554_output_state |= pin_mask;
    } else {
        tca9554_output_state &= ~pin_mask;
    }
    return tca9554_write(tca9554_output_state);
}

// =============================================================================
// ST7701 Initialization via 3-wire SPI (bit-banged through TCA9554)
// =============================================================================

// Note: ST7701 uses a special 9-bit SPI protocol
// We bit-bang it through the IO expander since it's only needed for init

#define ST7701_SDA_PIN  (1 << 2)  // EXIO2
#define ST7701_SCK_PIN  (1 << 5)  // EXIO5

static void st7701_write_byte(uint8_t data, bool is_command)
{
    // First bit: 0 = command, 1 = data
    tca9554_set_pin(EXIO_LCD_CS, false);  // CS low
    vTaskDelay(1);
    
    // Send DC bit
    tca9554_set_pin(ST7701_SDA_PIN, !is_command);
    tca9554_set_pin(ST7701_SCK_PIN, false);
    vTaskDelay(1);
    tca9554_set_pin(ST7701_SCK_PIN, true);
    vTaskDelay(1);
    
    // Send 8 data bits
    for (int i = 7; i >= 0; i--) {
        tca9554_set_pin(ST7701_SDA_PIN, (data >> i) & 0x01);
        tca9554_set_pin(ST7701_SCK_PIN, false);
        vTaskDelay(1);
        tca9554_set_pin(ST7701_SCK_PIN, true);
        vTaskDelay(1);
    }
    
    tca9554_set_pin(EXIO_LCD_CS, true);  // CS high
}

static void st7701_write_cmd(uint8_t cmd)
{
    st7701_write_byte(cmd, true);
}

static void st7701_write_data(uint8_t data)
{
    st7701_write_byte(data, false);
}

static void st7701_init_sequence(void)
{
    // Estado inicial: TP_RST=1, BL_EN=1, LCD_RST=1, BUZZER=0 (apagado)
    uint8_t initial_state = EXIO_TP_RST | EXIO_BL_EN | EXIO_LCD_RST;
    tca9554_write(initial_state);
    
    // Reset LCD
    tca9554_set_pin(EXIO_LCD_RST, false);
    vTaskDelay(pdMS_TO_TICKS(20));
    tca9554_set_pin(EXIO_LCD_RST, true);
    vTaskDelay(pdMS_TO_TICKS(120));
    
    // ST7701S initialization sequence for 480x480 RGB
    // This sequence is vendor-specific and may need adjustment
    
    // Command 2 BK0
    st7701_write_cmd(0xFF);
    st7701_write_data(0x77);
    st7701_write_data(0x01);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    st7701_write_data(0x10);
    
    // Display Line Setting
    st7701_write_cmd(0xC0);
    st7701_write_data(0x3B);
    st7701_write_data(0x00);
    
    // Porch Control
    st7701_write_cmd(0xC1);
    st7701_write_data(0x0D);
    st7701_write_data(0x02);
    
    // Inversion selection & Frame Rate Control
    st7701_write_cmd(0xC2);
    st7701_write_data(0x21);
    st7701_write_data(0x08);
    
    // RGB Control
    st7701_write_cmd(0xCD);
    st7701_write_data(0x08);
    
    // Command 2 BK1
    st7701_write_cmd(0xFF);
    st7701_write_data(0x77);
    st7701_write_data(0x01);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    st7701_write_data(0x11);
    
    // Vop Amplitude setting
    st7701_write_cmd(0xB0);
    st7701_write_data(0x60);
    
    // VCOM amplitude setting
    st7701_write_cmd(0xB1);
    st7701_write_data(0x32);
    
    // VGH Voltage setting
    st7701_write_cmd(0xB2);
    st7701_write_data(0x07);
    
    // VGL Voltage setting
    st7701_write_cmd(0xB3);
    st7701_write_data(0x80);
    
    // Power Control 1
    st7701_write_cmd(0xB5);
    st7701_write_data(0x49);
    
    // Power Control 2
    st7701_write_cmd(0xB7);
    st7701_write_data(0x85);
    
    // Power Control 3
    st7701_write_cmd(0xB8);
    st7701_write_data(0x21);
    
    // Source pre_drive timing
    st7701_write_cmd(0xC1);
    st7701_write_data(0x78);
    
    // Source EQ2 Setting
    st7701_write_cmd(0xC2);
    st7701_write_data(0x78);
    
    // MIPI Setting
    st7701_write_cmd(0xE0);
    st7701_write_data(0x00);
    st7701_write_data(0x1B);
    st7701_write_data(0x02);
    
    st7701_write_cmd(0xE1);
    st7701_write_data(0x08);
    st7701_write_data(0xA0);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    st7701_write_data(0x07);
    st7701_write_data(0xA0);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    st7701_write_data(0x44);
    st7701_write_data(0x44);
    
    st7701_write_cmd(0xE2);
    st7701_write_data(0x11);
    st7701_write_data(0x11);
    st7701_write_data(0x44);
    st7701_write_data(0x44);
    st7701_write_data(0xED);
    st7701_write_data(0xA0);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    st7701_write_data(0xEC);
    st7701_write_data(0xA0);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    
    // End Command 2
    st7701_write_cmd(0xFF);
    st7701_write_data(0x77);
    st7701_write_data(0x01);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    st7701_write_data(0x00);
    
    // Sleep Out
    st7701_write_cmd(0x11);
    vTaskDelay(pdMS_TO_TICKS(120));
    
    // Display On
    st7701_write_cmd(0x29);
    vTaskDelay(pdMS_TO_TICKS(20));
    
    ESP_LOGI(TAG, "ST7701 initialization complete");
}

// =============================================================================
// RGB Panel Configuration
// =============================================================================

static esp_err_t rgb_panel_init(uint16_t *framebuffer)
{
    ESP_LOGI(TAG, "Initializing RGB panel...");
    
    esp_lcd_rgb_panel_config_t panel_config = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = LCD_PIXEL_CLOCK_HZ,
            .h_res = LCD_H_RES,
            .v_res = LCD_V_RES,
            .hsync_back_porch = LCD_HSYNC_BACK_PORCH,
            .hsync_front_porch = LCD_HSYNC_FRONT_PORCH,
            .hsync_pulse_width = LCD_HSYNC_PULSE_WIDTH,
            .vsync_back_porch = LCD_VSYNC_BACK_PORCH,
            .vsync_front_porch = LCD_VSYNC_FRONT_PORCH,
            .vsync_pulse_width = LCD_VSYNC_PULSE_WIDTH,
            .flags = {
                .pclk_active_neg = true,
            },
        },
        .data_width = 16,
        .bits_per_pixel = 16,
        .num_fbs = 1,
        .bounce_buffer_size_px = 0,
        .sram_trans_align = 8,
        .psram_trans_align = 64,
        .hsync_gpio_num = LCD_GPIO_HSYNC,
        .vsync_gpio_num = LCD_GPIO_VSYNC,
        .de_gpio_num = LCD_GPIO_DE,
        .pclk_gpio_num = LCD_GPIO_PCLK,
        .disp_gpio_num = -1,
        .data_gpio_nums = {
            LCD_GPIO_DATA0,  LCD_GPIO_DATA1,  LCD_GPIO_DATA2,  LCD_GPIO_DATA3,
            LCD_GPIO_DATA4,  LCD_GPIO_DATA5,  LCD_GPIO_DATA6,  LCD_GPIO_DATA7,
            LCD_GPIO_DATA8,  LCD_GPIO_DATA9,  LCD_GPIO_DATA10, LCD_GPIO_DATA11,
            LCD_GPIO_DATA12, LCD_GPIO_DATA13, LCD_GPIO_DATA14, LCD_GPIO_DATA15,
        },
        .flags = {
            .fb_in_psram = true,
        },
    };
    
    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panel_config, &panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    
    ESP_LOGI(TAG, "RGB panel initialized");
    return ESP_OK;
}

// =============================================================================
// Public API
// =============================================================================

esp_err_t lcd_init(uint16_t *framebuffer)
{
    esp_err_t ret;
    
    lcd_framebuffer = framebuffer;
    
    // Initialize TCA9554 IO expander
    ESP_LOGI(TAG, "Initializing TCA9554 IO expander...");
    ret = tca9554_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "TCA9554 init failed: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Set initial pin states
    tca9554_write(0xFF);  // All high
    tca9554_set_pin(EXIO_BUZZER, false);  // Buzzer off
    
    // Initialize ST7701 via SPI
    ESP_LOGI(TAG, "Initializing ST7701...");
    st7701_init_sequence();
    
    // Initialize RGB panel
    ret = rgb_panel_init(framebuffer);
    if (ret != ESP_OK) {
        return ret;
    }
    
    // Turn on backlight
    lcd_backlight(true);
    
    ESP_LOGI(TAG, "LCD initialization complete");
    return ESP_OK;
}

void lcd_draw_bitmap(int x, int y, int w, int h, const uint16_t *data)
{
    if (panel_handle == NULL) return;
    esp_lcd_panel_draw_bitmap(panel_handle, x, y, x + w, y + h, data);
}

void lcd_fill_color(uint16_t color)
{
    if (lcd_framebuffer == NULL) return;
    
    for (int i = 0; i < LCD_H_RES * LCD_V_RES; i++) {
        lcd_framebuffer[i] = color;
    }
    
    lcd_draw_bitmap(0, 0, LCD_H_RES, LCD_V_RES, lcd_framebuffer);
}

void lcd_draw_text(int x, int y, const char *text, uint16_t color)
{
    if (lcd_framebuffer == NULL) return;
    
    int cursor_x = x;
    int cursor_y = y;
    
    while (*text) {
        char c = *text++;
        if (c < 32 || c > 127) c = ' ';
        int idx = c - 32;
        
        // Draw character (simplified - just draws a block for now)
        for (int py = 0; py < 8; py++) {
            for (int px = 0; px < 8; px++) {
                int fx = cursor_x + px;
                int fy = cursor_y + py;
                if (fx >= 0 && fx < LCD_H_RES && fy >= 0 && fy < LCD_V_RES) {
                    // Simple block character for now
                    if (c != ' ') {
                        lcd_framebuffer[fy * LCD_H_RES + fx] = color;
                    }
                }
            }
        }
        
        cursor_x += 8;
        if (cursor_x >= LCD_H_RES - 8) {
            cursor_x = x;
            cursor_y += 10;
        }
    }
    
    lcd_draw_bitmap(0, 0, LCD_H_RES, LCD_V_RES, lcd_framebuffer);
}

void lcd_backlight(bool on)
{
    tca9554_set_pin(EXIO_LCD_BL, on);
    ESP_LOGI(TAG, "Backlight %s", on ? "ON" : "OFF");
}

void lcd_refresh(void)
{
    if (panel_handle == NULL || lcd_framebuffer == NULL) return;
    lcd_draw_bitmap(0, 0, LCD_H_RES, LCD_V_RES, lcd_framebuffer);
}
