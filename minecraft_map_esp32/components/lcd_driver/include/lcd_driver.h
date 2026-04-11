/**
 * @file lcd_driver.h
 * @brief LCD driver for ST7701 via RGB interface with TCA9554 IO expander
 */

#ifndef LCD_DRIVER_H
#define LCD_DRIVER_H

#include <stdint.h>
#include "esp_err.h"

/**
 * @brief Initialize LCD hardware
 * @param framebuffer Pointer to framebuffer in PSRAM (RGB565, 480x480)
 * @return ESP_OK on success
 */
esp_err_t lcd_init(uint16_t *framebuffer);

/**
 * @brief Draw bitmap to LCD
 * @param x X offset
 * @param y Y offset  
 * @param w Width
 * @param h Height
 * @param data RGB565 pixel data
 */
void lcd_draw_bitmap(int x, int y, int w, int h, const uint16_t *data);

/**
 * @brief Fill entire screen with color
 * @param color RGB565 color
 */
void lcd_fill_color(uint16_t color);

/**
 * @brief Draw simple text (8x8 font)
 * @param x X position
 * @param y Y position
 * @param text Text string
 * @param color RGB565 color
 */
void lcd_draw_text(int x, int y, const char *text, uint16_t color);

/**
 * @brief Set backlight on/off
 * @param on true to turn on
 */
void lcd_backlight(bool on);

/**
 * @brief Refresh LCD from framebuffer
 */
void lcd_refresh(void);

#endif // LCD_DRIVER_H
