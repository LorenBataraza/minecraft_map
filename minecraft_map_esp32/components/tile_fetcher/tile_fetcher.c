/**
 * @file tile_fetcher.c
 * @brief Tile downloader from OpenStreetMap
 * 
 * Corregido para usar hostname correcto (no IP directa)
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

static const char *TAG = "TILE_FETCH";

// Tile server configuration
#define TILE_URL_FORMAT     "http://%s/%d/%d/%d.png"
#define USER_AGENT          "ESP32-MinecraftMap/1.0 (contact@example.com)"
#define HTTP_TIMEOUT_MS     15000
#define TILE_SIZE           256

// Buffer para HTTP response
#define HTTP_BUFFER_SIZE    (64 * 1024)  // 64KB para tile PNG

// =============================================================================
// Tile coordinate calculation (Web Mercator)
// =============================================================================

void lat_lon_to_tile(float lat, float lon, int zoom, int *tile_x, int *tile_y)
{
    int n = 1 << zoom;  // 2^zoom
    
    // X coordinate
    *tile_x = (int)((lon + 180.0f) / 360.0f * n);
    
    // Y coordinate (Mercator projection)
    float lat_rad = lat * M_PI / 180.0f;
    *tile_y = (int)((1.0f - asinhf(tanf(lat_rad)) / M_PI) / 2.0f * n);
    
    // Clamp to valid range
    if (*tile_x < 0) *tile_x = 0;
    if (*tile_x >= n) *tile_x = n - 1;
    if (*tile_y < 0) *tile_y = 0;
    if (*tile_y >= n) *tile_y = n - 1;
}

// =============================================================================
// HTTP Response Handler
// =============================================================================

typedef struct {
    uint8_t *buffer;
    int buffer_size;
    int data_len;
} http_response_t;

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    http_response_t *resp = (http_response_t *)evt->user_data;
    
    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (resp && resp->buffer && evt->data_len > 0) {
                if (resp->data_len + evt->data_len <= resp->buffer_size) {
                    memcpy(resp->buffer + resp->data_len, evt->data, evt->data_len);
                    resp->data_len += evt->data_len;
                } else {
                    ESP_LOGW(TAG, "Buffer overflow, truncating data");
                }
            }
            break;
        default:
            break;
    }
    return ESP_OK;
}

// =============================================================================
// Tile Fetching
// =============================================================================

esp_err_t fetch_and_decode_tile(int tile_x, int tile_y, int zoom,
                                 uint8_t *output_buffer, int buf_width,
                                 int offset_x, int offset_y)
{
    esp_err_t ret = ESP_FAIL;
    
    // Allocate HTTP buffer in PSRAM
    uint8_t *http_buffer = heap_caps_malloc(HTTP_BUFFER_SIZE, MALLOC_CAP_SPIRAM);
    if (!http_buffer) {
        ESP_LOGE(TAG, "Failed to allocate HTTP buffer");
        return ESP_ERR_NO_MEM;
    }
    
    http_response_t response = {
        .buffer = http_buffer,
        .buffer_size = HTTP_BUFFER_SIZE,
        .data_len = 0,
    };
    
    // Build URL with hostname (NOT IP)
    char url[256];
    snprintf(url, sizeof(url), TILE_URL_FORMAT,
             TILE_SERVER_HOST, zoom, tile_x, tile_y);
    
    ESP_LOGI(TAG, "Downloading: %s", url);
    
    // Configure HTTP client
    esp_http_client_config_t config = {
        .url = url,
        .event_handler = http_event_handler,
        .user_data = &response,
        .timeout_ms = HTTP_TIMEOUT_MS,
        .user_agent = USER_AGENT,
        .buffer_size = 4096,
        .buffer_size_tx = 1024,
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        ESP_LOGE(TAG, "Failed to create HTTP client");
        free(http_buffer);
        return ESP_FAIL;
    }
    
    // Perform HTTP request
    ret = esp_http_client_perform(client);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "HTTP request failed: %s", esp_err_to_name(ret));
        goto cleanup;
    }
    
    int status_code = esp_http_client_get_status_code(client);
    
    if (status_code != 200) {
        ESP_LOGE(TAG, "HTTP error: %d", status_code);
        ret = ESP_FAIL;
        goto cleanup;
    }
    
    ESP_LOGI(TAG, "Downloaded %d bytes", response.data_len);
    
    // Decode PNG
    unsigned char *decoded_image = NULL;
    unsigned width, height;
    
    unsigned error = lodepng_decode32(&decoded_image, &width, &height,
                                       http_buffer, response.data_len);
    
    if (error) {
        ESP_LOGE(TAG, "PNG decode error %u: %s", error, lodepng_error_text(error));
        ret = ESP_FAIL;
        goto cleanup;
    }
    
    if (width != TILE_SIZE || height != TILE_SIZE) {
        ESP_LOGW(TAG, "Unexpected tile size: %ux%u", width, height);
    }
    
    // Copy decoded RGBA to output buffer as RGB888
    // decoded_image is RGBA (4 bytes per pixel)
    // output_buffer is RGB888 (3 bytes per pixel)
    for (int y = 0; y < TILE_SIZE && (offset_y + y) < buf_width; y++) {
        for (int x = 0; x < TILE_SIZE && (offset_x + x) < buf_width; x++) {
            int src_idx = (y * TILE_SIZE + x) * 4;  // RGBA
            int dst_idx = ((offset_y + y) * buf_width + (offset_x + x)) * 3;  // RGB888
            
            output_buffer[dst_idx + 0] = decoded_image[src_idx + 0];  // R
            output_buffer[dst_idx + 1] = decoded_image[src_idx + 1];  // G
            output_buffer[dst_idx + 2] = decoded_image[src_idx + 2];  // B
        }
    }
    
    free(decoded_image);
    ret = ESP_OK;
    ESP_LOGI(TAG, "Tile decoded successfully");
    
cleanup:
    esp_http_client_cleanup(client);
    free(http_buffer);
    
    // Rate limiting - esperar 100ms entre requests
    vTaskDelay(pdMS_TO_TICKS(100));
    
    return ret;
}

// =============================================================================
// Fetch multiple tiles (2x2 grid)
// =============================================================================

esp_err_t fetch_tiles_grid(float lat, float lon, int zoom, uint8_t *output_buffer, int buf_size)
{
    int center_x, center_y;
    lat_lon_to_tile(lat, lon, zoom, &center_x, &center_y);
    
    ESP_LOGI(TAG, "Center tile: (%d, %d) at zoom %d", center_x, center_y, zoom);
    
    // Clear buffer
    memset(output_buffer, 128, buf_size);  // Gray background
    
    // Fetch 2x2 grid of tiles
    int tiles_fetched = 0;
    
    for (int ty = 0; ty < 2; ty++) {
        for (int tx = 0; tx < 2; tx++) {
            int tile_x = center_x + tx;
            int tile_y = center_y + ty;
            int offset_x = tx * TILE_SIZE;
            int offset_y = ty * TILE_SIZE;
            
            esp_err_t ret = fetch_and_decode_tile(tile_x, tile_y, zoom,
                                                   output_buffer, 512,
                                                   offset_x, offset_y);
            if (ret == ESP_OK) {
                tiles_fetched++;
            } else {
                ESP_LOGW(TAG, "Failed to fetch tile (%d, %d)", tile_x, tile_y);
            }
        }
    }
    
    ESP_LOGI(TAG, "Fetched %d/4 tiles", tiles_fetched);
    
    return (tiles_fetched > 0) ? ESP_OK : ESP_FAIL;
}
