#include "wifi_ap.h"
#include <string.h>
#include "esp_check.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static const char *TAG = "WIFI";

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_id == WIFI_EVENT_AP_START) {
        ESP_LOGI(TAG, "AP interface started");
    } else if (event_id == WIFI_EVENT_AP_STOP) {
        ESP_LOGI(TAG, "AP interface stopped");
    } else if (event_id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t *event = (wifi_event_ap_staconnected_t *)event_data;
        ESP_LOGI(TAG, "Station connected, MAC: %02x:%02x:%02x:%02x:%02x:%02x",
                 event->mac[0], event->mac[1], event->mac[2],
                 event->mac[3], event->mac[4], event->mac[5]);
    } else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t *event = (wifi_event_ap_stadisconnected_t *)event_data;
        ESP_LOGI(TAG, "Station disconnected, MAC: %02x:%02x:%02x:%02x:%02x:%02x",
                 event->mac[0], event->mac[1], event->mac[2],
                 event->mac[3], event->mac[4], event->mac[5]);
    }
}

static esp_err_t wifi_common_init(void)
{
    ESP_LOGI(TAG, "Free heap before WiFi init: %u bytes",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT));

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(ret, TAG, "nvs_flash_init failed");

    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "esp_netif_init failed");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "event loop init failed");

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&cfg), TAG, "esp_wifi_init failed");

    ESP_LOGI(TAG, "Free heap after WiFi init: %u bytes",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT));

    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(WIFI_EVENT,
                                                            ESP_EVENT_ANY_ID,
                                                            &wifi_event_handler,
                                                            NULL,
                                                            NULL),
                        TAG, "WiFi event handler register failed");

    return ESP_OK;
}

esp_err_t wifi_ap_init(void)
{
    ESP_RETURN_ON_ERROR(wifi_common_init(), TAG, "WiFi common init failed");

    esp_netif_t *ap_netif = esp_netif_create_default_wifi_ap();
    if (ap_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create AP netif");
        return ESP_FAIL;
    }

    esp_netif_ip_info_t ip_info = {
        .ip = WIFI_AP_IP,
        .gw = WIFI_AP_IP,
        .netmask = WIFI_AP_NETMASK,
    };
    ESP_RETURN_ON_ERROR(esp_netif_dhcps_stop(ap_netif), TAG, "DHCP server stop failed");
    ESP_RETURN_ON_ERROR(esp_netif_set_ip_info(ap_netif, &ip_info), TAG, "AP IP set failed");
    ESP_RETURN_ON_ERROR(esp_netif_dhcps_start(ap_netif), TAG, "DHCP server start failed");

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = WIFI_AP_SSID,
            .ssid_len = strlen(WIFI_AP_SSID),
            .channel = WIFI_AP_CHANNEL,
            .password = WIFI_AP_PASSWORD,
            .max_connection = WIFI_AP_MAX_CONN,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .required = false,
            },
        },
    };

    if (strlen(WIFI_AP_PASSWORD) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }

    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_AP), TAG, "set AP mode failed");

    wifi_country_t country = {
        .cc = "CN",
        .schan = 1,
        .nchan = 13,
        .policy = WIFI_COUNTRY_POLICY_MANUAL,
    };
    ESP_RETURN_ON_ERROR(esp_wifi_set_country(&country), TAG, "set WiFi country failed");

    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &wifi_config), TAG, "set AP config failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "WiFi start failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_max_tx_power(40), TAG, "set WiFi TX power failed");

    uint8_t mac[6];
    ESP_RETURN_ON_ERROR(esp_wifi_get_mac(WIFI_IF_AP, mac), TAG, "get AP MAC failed");

    int8_t tx_power;
    ESP_RETURN_ON_ERROR(esp_wifi_get_max_tx_power(&tx_power), TAG, "get WiFi TX power failed");

    ESP_LOGI(TAG, "Free heap after AP start: %u bytes",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT));
    ESP_LOGI(TAG, "WiFi AP started");
    ESP_LOGI(TAG, "SSID: %s", WIFI_AP_SSID);
    ESP_LOGI(TAG, "Password: %s", WIFI_AP_PASSWORD);
    ESP_LOGI(TAG, "Channel: %d", WIFI_AP_CHANNEL);
    ESP_LOGI(TAG, "IP address: " IPSTR, IP2STR(&WIFI_AP_IP));
    ESP_LOGI(TAG, "AP MAC: %02x:%02x:%02x:%02x:%02x:%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    ESP_LOGI(TAG, "TX power: %.2f dBm", tx_power / 4.0f);

    return ESP_OK;
}

esp_err_t wifi_espnow_init(void)
{
    ESP_RETURN_ON_ERROR(wifi_common_init(), TAG, "WiFi common init failed");
    esp_netif_create_default_wifi_sta();

    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "set STA mode failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "WiFi start failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_max_tx_power(40), TAG, "set WiFi TX power failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_channel(WIFI_AP_CHANNEL, WIFI_SECOND_CHAN_NONE),
                        TAG, "set ESP-NOW channel failed");

    ESP_LOGI(TAG, "WiFi STA started for ESP-NOW, channel: %d", WIFI_AP_CHANNEL);
    return ESP_OK;
}

esp_err_t wifi_ap_get_channel(uint8_t *channel)
{
    uint8_t primary;
    wifi_second_chan_t second;
    esp_err_t ret = esp_wifi_get_channel(&primary, &second);
    if (ret == ESP_OK) {
        *channel = primary;
    }
    return ret;
}
