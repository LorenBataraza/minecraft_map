/**
 * @file main.c
 * @brief Diagnóstico simplificado para ESP32-S3-Touch-LCD-4 V2
 * 
 * OBJETIVO: Identificar el pin del buzzer en el TCA9554
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "nvs_flash.h"

static const char *TAG = "DIAG";

// I2C (bus único según scan previo)
#define I2C_SDA_PIN         GPIO_NUM_15
#define I2C_SCL_PIN         GPIO_NUM_7
#define I2C_FREQ_HZ         400000
#define TCA9554_ADDR        0x20

static uint8_t tca9554_state = 0x00;

// =============================================================================
// I2C y TCA9554
// =============================================================================

static esp_err_t i2c_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_SDA_PIN,
        .scl_io_num = I2C_SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_FREQ_HZ,
    };
    
    esp_err_t ret = i2c_param_config(I2C_NUM_0, &conf);
    if (ret != ESP_OK) return ret;
    return i2c_driver_install(I2C_NUM_0, conf.mode, 0, 0, 0);
}

static void i2c_scan(void)
{
    ESP_LOGI(TAG, "=== ESCANEANDO I2C ===");
    
    for (uint8_t addr = 1; addr < 127; addr++) {
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
        i2c_master_stop(cmd);
        esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(50));
        i2c_cmd_link_delete(cmd);
        
        if (ret == ESP_OK) {
            const char *name = "?";
            if (addr == 0x20) name = "TCA9554";
            else if (addr == 0x5D) name = "GT911";
            else if (addr == 0x51) name = "PCF85063";
            ESP_LOGI(TAG, "  0x%02X - %s", addr, name);
        }
    }
}

static esp_err_t tca9554_init(void)
{
    uint8_t data[2] = {0x03, 0x00};  // Config: all outputs
    return i2c_master_write_to_device(I2C_NUM_0, TCA9554_ADDR, data, 2, pdMS_TO_TICKS(100));
}

static esp_err_t tca9554_write(uint8_t value)
{
    uint8_t data[2] = {0x01, value};
    tca9554_state = value;
    return i2c_master_write_to_device(I2C_NUM_0, TCA9554_ADDR, data, 2, pdMS_TO_TICKS(100));
}

// =============================================================================
// TEST DE PINES - El más importante
// =============================================================================

static void test_pin_individual(int pin, const char* nombre)
{
    uint8_t mask = (1 << pin);
    
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, ">>> EXIO%d (%s) - Poniendo HIGH...", pin, nombre);
    
    tca9554_write(mask);
    vTaskDelay(pdMS_TO_TICKS(800));
    
    tca9554_write(0x00);
    vTaskDelay(pdMS_TO_TICKS(400));
}

static void test_all_pins(void)
{
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "============================================");
    ESP_LOGI(TAG, "  TEST DE PINES TCA9554");
    ESP_LOGI(TAG, "============================================");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Vamos a activar cada pin individualmente.");
    ESP_LOGI(TAG, "ESCUCHA en qué pin suena el buzzer.");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Según tabla Waveshare V2:");
    ESP_LOGI(TAG, "  EXIO0 = TP_RST");
    ESP_LOGI(TAG, "  EXIO1 = BL_EN");
    ESP_LOGI(TAG, "  EXIO2 = LCD_RST");
    ESP_LOGI(TAG, "  EXIO3 = SD_CS");
    ESP_LOGI(TAG, "  EXIO4 = BLC");
    ESP_LOGI(TAG, "  EXIO5 = BEE_EN (BUZZER?)");
    ESP_LOGI(TAG, "  EXIO6 = RTC_INT");
    ESP_LOGI(TAG, "  EXIO7 = DO1");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Comenzando en 3 segundos...");
    vTaskDelay(pdMS_TO_TICKS(3000));
    
    // Empezar con todo en LOW
    ESP_LOGI(TAG, "Estado inicial: TODO LOW (0x00)");
    tca9554_write(0x00);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    // Test cada pin
    test_pin_individual(0, "TP_RST");
    test_pin_individual(1, "BL_EN");
    test_pin_individual(2, "LCD_RST");
    test_pin_individual(3, "SD_CS");
    test_pin_individual(4, "BLC");
    test_pin_individual(5, "BEE_EN");
    test_pin_individual(6, "RTC_INT");
    test_pin_individual(7, "DO1");
    
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "============================================");
    ESP_LOGI(TAG, "  FIN DEL TEST");
    ESP_LOGI(TAG, "============================================");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "¿En qué EXIO sonó el buzzer?");
    ESP_LOGI(TAG, "");
    
    // Ahora probar con TODO HIGH
    ESP_LOGI(TAG, "Ahora probando con TODO HIGH (0xFF)...");
    tca9554_write(0xFF);
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    ESP_LOGI(TAG, "Y ahora TODO LOW (0x00)...");
    tca9554_write(0x00);
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Si el buzzer suena cuando está en HIGH -> es ACTIVE HIGH");
    ESP_LOGI(TAG, "Si el buzzer suena cuando está en LOW -> es ACTIVE LOW");
}

// =============================================================================
// TEST DE BACKLIGHT
// =============================================================================

static void test_backlight(void)
{
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "=== TEST BACKLIGHT ===");
    ESP_LOGI(TAG, "Probando EXIO1 (BL_EN) y EXIO4 (BLC)...");
    ESP_LOGI(TAG, "");
    
    // Solo BL_EN
    ESP_LOGI(TAG, "Solo EXIO1 (BL_EN) = HIGH");
    tca9554_write(0x02);  // bit 1
    vTaskDelay(pdMS_TO_TICKS(1500));
    
    // Solo BLC
    ESP_LOGI(TAG, "Solo EXIO4 (BLC) = HIGH");
    tca9554_write(0x10);  // bit 4
    vTaskDelay(pdMS_TO_TICKS(1500));
    
    // Ambos
    ESP_LOGI(TAG, "EXIO1 + EXIO4 = HIGH");
    tca9554_write(0x12);  // bits 1 y 4
    vTaskDelay(pdMS_TO_TICKS(1500));
    
    // Estado de trabajo sugerido
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Configurando estado de trabajo:");
    ESP_LOGI(TAG, "EXIO0=1 (TP_RST), EXIO1=1 (BL_EN), EXIO2=1 (LCD_RST)");
    ESP_LOGI(TAG, "= 0x07");
    tca9554_write(0x07);
}

// =============================================================================
// MAIN
// =============================================================================

void app_main(void)
{
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    printf("\n\n\n");
    ESP_LOGI(TAG, "********************************************");
    ESP_LOGI(TAG, "*  DIAGNÓSTICO TCA9554 - Waveshare V2     *");
    ESP_LOGI(TAG, "********************************************");
    printf("\n");
    
    nvs_flash_init();
    
    // Init I2C
    ESP_ERROR_CHECK(i2c_init());
    
    // Scan I2C
    i2c_scan();
    
    // Init TCA9554
    esp_err_t ret = tca9554_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "TCA9554 init FAILED: %s", esp_err_to_name(ret));
        return;
    }
    ESP_LOGI(TAG, "TCA9554 inicializado OK");
    
    // TEST PRINCIPAL: Encontrar el buzzer
    test_all_pins();
    
    // TEST SECUNDARIO: Backlight
    test_backlight();
    
    // Loop final - mantener estado
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Entrando en loop. Backlight debería estar ON.");
    ESP_LOGI(TAG, "Buzzer debería estar OFF (EXIO5 = LOW).");
    
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5000));
        ESP_LOGI(TAG, "... estado actual TCA9554: 0x%02X", tca9554_state);
    }
}