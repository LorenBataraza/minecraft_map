/**
 * @file tile_fetcher.c
 * @brief HTTP tile fetcher and PNG decoder for OpenStreetMap tiles
 * 
 * Downloads tiles from OpenTopoMap (HTTP) and decodes PNG using lodepng.
 */

#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_heap_caps.h"

#include "tile_fetcher.h"
#include "board_config.h"
#include "lodepng.h"

#define TILE_SERVER_IP "151.101.1.67"
static const char *TAG = "TILE_FETCH";

// HTTP receive buffer
static uint8_t *http_buffer = NULL;
static int http_buffer_len = 0;

/**
 * @brief Convert latitude/longitude to tile coordinates
 * 
 * Uses Web Mercator projection (EPSG:3857)
 * Formula from: https://wiki.openstreetmap.org/wiki/Slippy_map_tilenames
 */
void lat_lon_to_tile(float lat, float lon, int zoom, int *tile_x, int *tile_y)
{
    int n = 1 << zoom;  // 2^zoom
    
    // X is simple linear mapping
    *tile_x = (int)((lon + 180.0f) / 360.0f * n);
    
    // Y uses Mercator projection (that's why it has asinh/tan)
    float lat_rad = lat * M_PI / 180.0f;
    *tile_y = (int)((1.0f - asinhf(tanf(lat_rad)) / M_PI) / 2.0f * n);
    
    // Clamp to valid range
    if (*tile_x < 0) *tile_x = 0;
    if (*tile_x >= n) *tile_x = n - 1;
    if (*tile_y < 0) *tile_y = 0;
    if (*tile_y >= n) *tile_y = n - 1;
}

/**
 * @brief HTTP event handler
 */
static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (!esp_http_client_is_chunked_response(evt->client)) {
                if (http_buffer && (http_buffer_len + evt->data_len < HTTP_RECV_BUFFER_SIZE)) {
                    memcpy(http_buffer + http_buffer_len, evt->data, evt->data_len);
                    http_buffer_len += evt->data_len;
                }
            }
            break;
        default:
            break;
    }
    return ESP_OK;
}

/**
 * @brief Download a single tile from the server
 */
static esp_err_t download_tile(int zoom, int tile_x, int tile_y, uint8_t **png_data, size_t *png_size)
{
    char url[128];
    snprintf(url, sizeof(url), "http://%s/%d/%d/%d.png", 
             TILE_SERVER_IP, zoom, tile_x, tile_y);
    
    ESP_LOGI(TAG, "Downloading: %s", url);
    
    // Allocate HTTP buffer in PSRAM
    if (http_buffer == NULL) {
        http_buffer = heap_caps_malloc(HTTP_RECV_BUFFER_SIZE, MALLOC_CAP_SPIRAM);
        if (http_buffer == NULL) {
            ESP_LOGE(TAG, "Failed to allocate HTTP buffer");
            return ESP_ERR_NO_MEM;
        }
    }
    http_buffer_len = 0;
    
    esp_http_client_config_t config = {
        .url = url,
        .event_handler = http_event_handler,
        .timeout_ms = 10000,
        .user_agent = "MinecraftMapESP32/1.0",
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "Failed to init HTTP client");
        return ESP_FAIL;
    }
    
    esp_err_t err = esp_http_client_perform(client);
    
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        if (status == 200) {
            *png_data = http_buffer;
            *png_size = http_buffer_len;
            ESP_LOGI(TAG, "Downloaded %d bytes", http_buffer_len);
        } else {
            ESP_LOGE(TAG, "HTTP error: %d", status);
            err = ESP_FAIL;
        }
    } else {
        ESP_LOGE(TAG, "HTTP request failed: %s", esp_err_to_name(err));
    }
    
    esp_http_client_cleanup(client);
    return err;
}

/**
 * @brief Decode PNG and copy to destination buffer
 */
static esp_err_t decode_png_to_buffer(
    const uint8_t *png_data, size_t png_size,
    uint8_t *dest_buffer, int dest_stride,
    int dest_x, int dest_y)
{
    unsigned char *image = NULL;
    unsigned width, height;
    
    // Decode PNG (lodepng outputs RGBA)
    unsigned error = lodepng_decode32(&image, &width, &height, png_data, png_size);
    
    if (error) {
        ESP_LOGE(TAG, "PNG decode error %u: %s", error, lodepng_error_text(error));
        return ESP_FAIL;
    }
    
    if (width != TILE_SIZE || height != TILE_SIZE) {
        ESP_LOGW(TAG, "Unexpected tile size: %ux%u (expected %dx%d)", 
                 width, height, TILE_SIZE, TILE_SIZE);
    }
    
    // Copy RGBA to RGB in destination buffer
    for (unsigned y = 0; y < height && y < TILE_SIZE; y++) {
        for (unsigned x = 0; x < width && x < TILE_SIZE; x++) {
            int src_idx = (y * width + x) * 4;  // RGBA
            int dst_x = dest_x + x;
            int dst_y = dest_y + y;
            int dst_idx = (dst_y * dest_stride + dst_x) * 3;  // RGB
            
            dest_buffer[dst_idx + 0] = image[src_idx + 0];  // R
            dest_buffer[dst_idx + 1] = image[src_idx + 1];  // G
            dest_buffer[dst_idx + 2] = image[src_idx + 2];  // B
        }
    }
    
    free(image);  // lodepng uses malloc
    
    ESP_LOGI(TAG, "Decoded tile %ux%u to position (%d, %d)", width, height, dest_x, dest_y);
    return ESP_OK;
}

/**
 * @brief Fetch a tile and decode it directly to the work buffer
 */
esp_err_t fetch_and_decode_tile(
    int zoom, int tile_x, int tile_y,
    uint8_t *dest_buffer,
    int dest_stride,
    int dest_x, int dest_y)
{
    uint8_t *png_data = NULL;
    size_t png_size = 0;
    
    // Download tile
    esp_err_t ret = download_tile(zoom, tile_x, tile_y, &png_data, &png_size);
    if (ret != ESP_OK) {
        return ret;
    }
    
    // Decode and copy to buffer
    ret = decode_png_to_buffer(png_data, png_size, dest_buffer, dest_stride, dest_x, dest_y);
    
    // Rate limiting - be nice to the tile server
    vTaskDelay(pdMS_TO_TICKS(100));
    
    return ret;
}
