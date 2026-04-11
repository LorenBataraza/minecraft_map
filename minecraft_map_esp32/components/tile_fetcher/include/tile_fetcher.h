/**
 * @file tile_fetcher.h
 * @brief HTTP tile fetcher and PNG decoder for OpenStreetMap tiles
 */

#ifndef TILE_FETCHER_H
#define TILE_FETCHER_H

#include <stdint.h>
#include "esp_err.h"

/**
 * @brief Convert lat/lon to tile coordinates
 * @param lat Latitude in degrees
 * @param lon Longitude in degrees
 * @param zoom Zoom level (0-19)
 * @param tile_x Output tile X coordinate
 * @param tile_y Output tile Y coordinate
 */
void lat_lon_to_tile(float lat, float lon, int zoom, int *tile_x, int *tile_y);

/**
 * @brief Fetch a tile from the server and decode PNG
 * @param zoom Zoom level
 * @param tile_x Tile X coordinate
 * @param tile_y Tile Y coordinate
 * @param dest_buffer Destination buffer (RGB888)
 * @param dest_stride Stride of destination buffer in pixels
 * @param dest_x X offset in destination
 * @param dest_y Y offset in destination
 * @return ESP_OK on success
 */
esp_err_t fetch_and_decode_tile(
    int zoom, int tile_x, int tile_y,
    uint8_t *dest_buffer,
    int dest_stride,
    int dest_x, int dest_y
);

#endif // TILE_FETCHER_H
