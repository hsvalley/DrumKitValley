#ifndef WIFI_AP_H
#define WIFI_AP_H

#include <stdint.h>
#include "esp_err.h"
#include "esp_netif_types.h"

// WiFi AP配置
#define WIFI_AP_SSID        "DrumKitValley"
#define WIFI_AP_PASSWORD    "12345678"
#define WIFI_AP_CHANNEL     1
#define WIFI_AP_MAX_CONN    4

// AP IP地址
#define WIFI_AP_IP          ((esp_ip4_addr_t){.addr = ESP_IP4TOADDR(192, 168, 4, 1)})

/**
 * @brief 初始化WiFi AP
 */
esp_err_t wifi_ap_init(void);

/**
 * @brief 获取当前WiFi信道
 *
 * @param channel 输出信道号
 * @return esp_err_t
 */
esp_err_t wifi_ap_get_channel(uint8_t *channel);

#endif // WIFI_AP_H
