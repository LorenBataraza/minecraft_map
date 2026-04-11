/**
 * @file board_config.h
 * @brief Hardware configuration for Waveshare ESP32-S3-Touch-LCD-4
 * 
 * Pin mapping based on Waveshare official documentation.
 * This board uses TCA9554 I/O expander for LCD control signals.
 */

#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "driver/gpio.h"

// =============================================================================
// LCD Configuration (ST7701 - RGB Interface)
// =============================================================================

#define LCD_H_RES               480
#define LCD_V_RES               480
#define LCD_BIT_PER_PIXEL       16      // RGB565

// Pixel clock - 21MHz is safe, can try up to 26MHz
#define LCD_PIXEL_CLOCK_HZ      (21 * 1000 * 1000)

// RGB Data pins (directly connected to ESP32-S3)
#define LCD_GPIO_DATA0          GPIO_NUM_14   // B0
#define LCD_GPIO_DATA1          GPIO_NUM_38   // B1
#define LCD_GPIO_DATA2          GPIO_NUM_18   // B2
#define LCD_GPIO_DATA3          GPIO_NUM_17   // B3
#define LCD_GPIO_DATA4          GPIO_NUM_10   // B4
#define LCD_GPIO_DATA5          GPIO_NUM_39   // G0
#define LCD_GPIO_DATA6          GPIO_NUM_0    // G1
#define LCD_GPIO_DATA7          GPIO_NUM_45   // G2
#define LCD_GPIO_DATA8          GPIO_NUM_48   // G3
#define LCD_GPIO_DATA9          GPIO_NUM_47   // G4
#define LCD_GPIO_DATA10         GPIO_NUM_21   // G5
#define LCD_GPIO_DATA11         GPIO_NUM_1    // R0
#define LCD_GPIO_DATA12         GPIO_NUM_2    // R1
#define LCD_GPIO_DATA13         GPIO_NUM_42   // R2
#define LCD_GPIO_DATA14         GPIO_NUM_41   // R3
#define LCD_GPIO_DATA15         GPIO_NUM_40   // R4

// RGB Control signals
#define LCD_GPIO_PCLK           GPIO_NUM_41
#define LCD_GPIO_DE             GPIO_NUM_40
#define LCD_GPIO_VSYNC          GPIO_NUM_39
#define LCD_GPIO_HSYNC          GPIO_NUM_38

// Timing parameters for ST7701 480x480
#define LCD_HSYNC_BACK_PORCH    10
#define LCD_HSYNC_FRONT_PORCH   50
#define LCD_HSYNC_PULSE_WIDTH   8
#define LCD_VSYNC_BACK_PORCH    10
#define LCD_VSYNC_FRONT_PORCH   20
#define LCD_VSYNC_PULSE_WIDTH   8

// =============================================================================
// I2C Configuration
// =============================================================================

// I2C0 - IO Expander (TCA9554)
#define I2C0_SDA_PIN        GPIO_NUM_15
#define I2C0_SCL_PIN        GPIO_NUM_7
#define I2C0_FREQ_HZ            400000

// I2C1 - Touch (GT911)
#define I2C1_SDA_PIN            GPIO_NUM_15
#define I2C1_SCL_PIN            GPIO_NUM_6
#define I2C1_FREQ_HZ            400000

// I2C Addresses
#define TCA9554_ADDR            0x20
#define GT911_ADDR              0x5D    // Can also be 0x14

// =============================================================================
// TCA9554 IO Expander Pin Mapping (según tabla oficial Waveshare V2)
// =============================================================================
// Todas las definiciones son MÁSCARAS DE BITS

#define EXIO_TP_RST     (1 << 0)   // EXIO0 - Touch reset
#define EXIO_BL_EN      (1 << 1)   // EXIO1 - Backlight enable
#define EXIO_LCD_RST    (1 << 2)   // EXIO2 - LCD reset
#define EXIO_SD_CS      (1 << 3)   // EXIO3 - SD card CS
#define EXIO_BLC        (1 << 4)   // EXIO4 - Backlight control (extra?)
#define EXIO_BUZZER     (1 << 5)   // EXIO5 - Buzzer enable
#define EXIO_RTC_INT    (1 << 6)   // EXIO6 - RTC interrupt (input)
#define EXIO_DO1        (1 << 7)   // EXIO7 - Digital output 1

// Alias para compatibilidad con código existente
#define EXIO_LCD_BL     EXIO_BL_EN
#define EXIO_LCD_CS     EXIO_SD_CS
#define EXIO_TOUCH_RST  EXIO_TP_RST

// =============================================================================
// WiFi Configuration
// =============================================================================

#ifndef WIFI_SSID
#define WIFI_SSID               "Lacabraera"
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD           "qwertyui"
#endif

#define WIFI_MAXIMUM_RETRY      5

// =============================================================================
// Map Configuration
// =============================================================================

// Default coordinates (Buenos Aires)
#ifndef DEFAULT_LAT
#define DEFAULT_LAT             -34.6037f
#endif

#ifndef DEFAULT_LON
#define DEFAULT_LON             -58.3816f
#endif

#ifndef DEFAULT_ZOOM
#define DEFAULT_ZOOM            14
#endif

// Tile server (OpenTopoMap - supports HTTP)
#define TILE_SERVER_HOST        "tile.opentopomap.org"
#define TILE_SERVER_PORT        80
#define TILE_URL_FORMAT         "/%d/%d/%d.png"

// Tile properties
#define TILE_SIZE               256
#define TILES_NEEDED            2       // 2x2 grid = 512x512, cropped to 480x480

// =============================================================================
// Memory Configuration
// =============================================================================

// Use PSRAM for large buffers
#define USE_PSRAM               1

// Buffer sizes
#define HTTP_RECV_BUFFER_SIZE   (32 * 1024)     // 32KB for HTTP responses
#define PNG_DECODE_BUFFER_SIZE  (256 * 256 * 3) // 192KB per decoded tile
#define FRAMEBUFFER_SIZE        (LCD_H_RES * LCD_V_RES * 2) // 450KB RGB565

// =============================================================================
// Minecraft Palette
// =============================================================================

#define MINECRAFT_PALETTE_SIZE  36

#endif // BOARD_CONFIG_H
