/**
 * @file wifi_manager.h
 * @brief WiFi initialization and management
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include "esp_err.h"

/**
 * @brief Initialize WiFi in station mode and connect
 * @param ssid WiFi SSID
 * @param password WiFi password
 * @return ESP_OK on success
 */
esp_err_t wifi_init_sta(const char *ssid, const char *password);

/**
 * @brief Check if WiFi is connected
 * @return true if connected
 */
bool wifi_is_connected(void);

/**
 * @brief Get current IP address as string
 * @param ip_str Buffer to store IP string (at least 16 bytes)
 */
void wifi_get_ip_str(char *ip_str);

#endif // WIFI_MANAGER_H
