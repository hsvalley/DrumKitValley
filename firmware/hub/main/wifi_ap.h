#ifndef WIFI_AP_H
#define WIFI_AP_H

#include <stdint.h>
#include "esp_err.h"
#include "esp_netif_types.h"

#define WIFI_AP_SSID        "DrumKitValley"
#define WIFI_AP_PASSWORD    "12345678"
#define WIFI_AP_CHANNEL     1
#define WIFI_AP_MAX_CONN    4

#define WIFI_AP_IP          ((esp_ip4_addr_t){.addr = ESP_IP4TOADDR(192, 168, 4, 1)})
#define WIFI_AP_NETMASK     ((esp_ip4_addr_t){.addr = ESP_IP4TOADDR(255, 255, 255, 0)})

esp_err_t wifi_ap_init(void);
esp_err_t wifi_espnow_init(void);
esp_err_t wifi_ap_get_channel(uint8_t *channel);

#endif
