idf_component_register(
    SRCS "lcd_driver.c"
    INCLUDE_DIRS "include" "${CMAKE_SOURCE_DIR}/include"
    REQUIRES driver esp_lcd freertos
    PRIV_REQUIRES esp_psram
)
