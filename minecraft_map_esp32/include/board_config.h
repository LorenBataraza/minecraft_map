/**
 * @file board_config.h
 * @brief Hardware configuration for ESP32-S3-Touch-LCD-4 V2 (Waveshare)
 * 
 * VERIFICADO:
 * - I2C funciona en GPIO15/GPIO7
 * - Buzzer en EXIO5, ACTIVE HIGH
 * - Backlight en EXIO1
 * 
 * NOTA: Pines RGB ordenados según formato del panel (puede ser BGR)
 */

#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "driver/gpio.h"

// =============================================================================
// LCD Display Configuration
// =============================================================================
#define LCD_H_RES               480
#define LCD_V_RES               480
#define LCD_PIXEL_CLOCK_HZ      (16 * 1000 * 1000)

// LCD Timing parameters (ST7701)
#define LCD_HSYNC_BACK_PORCH    40
#define LCD_HSYNC_FRONT_PORCH   40
#define LCD_HSYNC_PULSE_WIDTH   4
#define LCD_VSYNC_BACK_PORCH    16
#define LCD_VSYNC_FRONT_PORCH   16
#define LCD_VSYNC_PULSE_WIDTH   4

// =============================================================================
// Minecraft Palette
// =============================================================================
#define MINECRAFT_PALETTE_SIZE  36

// =============================================================================
// I2C Configuration
// =============================================================================
#define I2C_SDA_PIN             GPIO_NUM_15
#define I2C_SCL_PIN             GPIO_NUM_7
#define I2C_FREQ_HZ             400000

#define I2C0_SDA_PIN            I2C_SDA_PIN
#define I2C0_SCL_PIN            I2C_SCL_PIN
#define I2C0_FREQ_HZ            I2C_FREQ_HZ

// I2C Device Addresses
#define TCA9554_ADDR            0x20
#define GT911_ADDR              0x5D
#define PCF85063_ADDR           0x51

// =============================================================================
// TCA9554 IO Expander Pin Mapping (CONFIRMADO)
// =============================================================================
#define EXIO_TP_RST             (1 << 0)   // 0x01 - Touch reset
#define EXIO_BL_EN              (1 << 1)   // 0x02 - Backlight enable
#define EXIO_LCD_RST            (1 << 2)   // 0x04 - LCD reset
#define EXIO_SD_CS              (1 << 3)   // 0x08 - SD card CS
#define EXIO_BLC                (1 << 4)   // 0x10 - Backlight control
#define EXIO_BUZZER             (1 << 5)   // 0x20 - Buzzer (ACTIVE HIGH)
#define EXIO_RTC_INT            (1 << 6)   // 0x40 - RTC interrupt
#define EXIO_DO1                (1 << 7)   // 0x80 - Digital output 1

#define EXIO_LCD_BL             EXIO_BL_EN
#define EXIO_LCD_CS             EXIO_SD_CS
#define EXIO_TOUCH_RST          EXIO_TP_RST

#define TCA9554_INIT_STATE      (EXIO_TP_RST | EXIO_BL_EN | EXIO_LCD_RST)

// =============================================================================
// LCD RGB Interface Pins
// =============================================================================

// Control signals
#define LCD_GPIO_PCLK           GPIO_NUM_41
#define LCD_GPIO_DE             GPIO_NUM_40
#define LCD_GPIO_VSYNC          GPIO_NUM_39
#define LCD_GPIO_HSYNC          GPIO_NUM_38

// =============================================================================
// DATA PINS - RGB565 format
// El panel ST7701 puede usar BGR, así que intercambiamos R y B
// 
// RGB565: RRRR RGGG GGGB BBBB
// Bits:   15-11 10-5  4-0
//
// data_gpio_nums[0]  = LSB (bit 0 de Blue)
// data_gpio_nums[15] = MSB (bit 4 de Red, que es bit 15 total)
// =============================================================================

// Si el panel es BGR, el orden físico es:
// BBBB BGGG GGGR RRRR
// Así que data[0-4] = Red, data[5-10] = Green, data[11-15] = Blue

// OPCIÓN 1: Orden BGR (intercambiado)
// Red (5 bits) - van primero si el panel es BGR
#define LCD_GPIO_DATA0          GPIO_NUM_46    // R1
#define LCD_GPIO_DATA1          GPIO_NUM_3     // R2
#define LCD_GPIO_DATA2          GPIO_NUM_8     // R3
#define LCD_GPIO_DATA3          GPIO_NUM_18    // R4
#define LCD_GPIO_DATA4          GPIO_NUM_17    // R5

// Green (6 bits) - en el medio
#define LCD_GPIO_DATA5          GPIO_NUM_14    // G0
#define LCD_GPIO_DATA6          GPIO_NUM_13    // G1
#define LCD_GPIO_DATA7          GPIO_NUM_12    // G2
#define LCD_GPIO_DATA8          GPIO_NUM_11    // G3
#define LCD_GPIO_DATA9          GPIO_NUM_10    // G4
#define LCD_GPIO_DATA10         GPIO_NUM_9     // G5

// Blue (5 bits) - al final si el panel es BGR  
#define LCD_GPIO_DATA11         GPIO_NUM_5     // B1
#define LCD_GPIO_DATA12         GPIO_NUM_45    // B2
#define LCD_GPIO_DATA13         GPIO_NUM_48    // B3
#define LCD_GPIO_DATA14         GPIO_NUM_47    // B4
#define LCD_GPIO_DATA15         GPIO_NUM_21    // B5

// =============================================================================
// Touch Panel
// =============================================================================
#define TOUCH_INT_PIN           GPIO_NUM_16

// =============================================================================
// SD Card
// =============================================================================
#define SD_MOSI_PIN             GPIO_NUM_1
#define SD_MISO_PIN             GPIO_NUM_4
#define SD_SCK_PIN              GPIO_NUM_2

// =============================================================================
// WiFi Configuration
// =============================================================================
#ifndef WIFI_SSID
#define WIFI_SSID               "YOUR_WIFI_SSID"
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"
#endif

#define WIFI_MAXIMUM_RETRY      10
#define WIFI_CONNECT_TIMEOUT_MS 30000

// =============================================================================
// Map Generator Configuration
// =============================================================================
#ifndef DEFAULT_LAT
#define DEFAULT_LAT             -34.6037f
#endif

#ifndef DEFAULT_LON
#define DEFAULT_LON             -58.3816f
#endif

#ifndef DEFAULT_ZOOM
#define DEFAULT_ZOOM            14
#endif

#define TILE_SERVER_HOST        "tile.openstreetmap.org"
#define TILE_SERVER_PORT        80

#endif // BOARD_CONFIG_H