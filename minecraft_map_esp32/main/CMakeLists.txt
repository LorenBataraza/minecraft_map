idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "../include"
    REQUIRES 
        driver 
        esp_lcd 
        esp_wifi 
        esp_http_client 
        nvs_flash
        esp_psram
        freertos
        wifi_manager
        lcd_driver
        tile_fetcher
        minecraft_processor
)
