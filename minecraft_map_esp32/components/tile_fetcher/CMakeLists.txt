idf_component_register(
    SRCS "tile_fetcher.c"
    INCLUDE_DIRS "include" "${CMAKE_SOURCE_DIR}/include"
    REQUIRES esp_http_client freertos driver
    PRIV_REQUIRES lodepng esp_psram
)
