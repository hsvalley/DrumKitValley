#include "espnow_sender.h"
#include "config.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "nvs_flash.h"
#include <string.h>

static const char *TAG = "ESPNOW_SENDER";
static uint8_t hub_mac[ESP_NOW_ETH_ALEN] = {0};
static bool peer_added = false;

// 初始化失败不再用 ESP_ERROR_CHECK（那会导致 abort -> 无限重启、串口反复上下、看不到日志）。
// 改为打印具体错误后返回，由调用者决定怎么处理。
#define ESPNOW_CHECK(x) do {                                            \
        esp_err_t e_ = (x);                                             \
        if (e_ != ESP_OK) {                                             \
            ESP_LOGE(TAG, "失败: %s -> %s", #x, esp_err_to_name(e_));    \
            return e_;                                                  \
        }                                                               \
    } while (0)

/**
 * @brief ESP-NOW发送回调
 */
static void espnow_send_cb(const esp_now_send_info_t *send_info, esp_now_send_status_t status)
{
    if (status == ESP_NOW_SEND_SUCCESS) {
        ESP_LOGD(TAG, "发送成功");
    } else {
        ESP_LOGW(TAG, "发送失败");
    }
}

esp_err_t espnow_sender_init(const uint8_t *hub_mac_addr)
{
    esp_err_t ret;

    // 初始化NVS
    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESPNOW_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESPNOW_CHECK(ret);

    // 初始化WiFi
    ESPNOW_CHECK(esp_netif_init());
    ESPNOW_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESPNOW_CHECK(esp_wifi_init(&cfg));
    ESPNOW_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESPNOW_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESPNOW_CHECK(esp_wifi_start());
    ESPNOW_CHECK(esp_wifi_set_max_tx_power(8)); // 单位 0.25dBm -> 8 = 2dBm（降低 RF 电流）

    // 设置WiFi信道
    ESPNOW_CHECK(esp_wifi_set_channel(ESPNOW_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE));

    // 初始化ESP-NOW
    ESPNOW_CHECK(esp_now_init());
    ESPNOW_CHECK(esp_now_register_send_cb(espnow_send_cb));

    // 保存中心设备MAC地址
    if (hub_mac_addr != NULL) {
        memcpy(hub_mac, hub_mac_addr, ESP_NOW_ETH_ALEN);

        // 添加对等设备
        esp_now_peer_info_t peer = {0};
        memcpy(peer.peer_addr, hub_mac, ESP_NOW_ETH_ALEN);
        peer.channel = ESPNOW_WIFI_CHANNEL;
        peer.ifidx = WIFI_IF_STA;
        peer.encrypt = false;

        ret = esp_now_add_peer(&peer);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "添加对等设备失败: %s", esp_err_to_name(ret));
            return ret;
        }
        peer_added = true;
        ESP_LOGI(TAG, "已添加中心设备: %02X:%02X:%02X:%02X:%02X:%02X",
                 hub_mac[0], hub_mac[1], hub_mac[2], hub_mac[3], hub_mac[4], hub_mac[5]);
    }

    ESP_LOGI(TAG, "ESP-NOW初始化成功");
    return ESP_OK;
}

esp_err_t espnow_send_drum_event(uint8_t velocity, uint8_t angle)
{
    if (!peer_added) {
        ESP_LOGE(TAG, "未添加对等设备");
        return ESP_ERR_INVALID_STATE;
    }

    espnow_drum_event_t event = {
        .velocity = velocity,
        .angle = angle
    };

    // 发送数据
    esp_err_t ret = esp_now_send(hub_mac, (uint8_t *)&event, sizeof(event));
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "发送失败: %s", esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t espnow_set_hub_mac(const uint8_t *mac_addr)
{
    if (peer_added) {
        // 先删除旧的对等设备
        esp_now_del_peer(hub_mac);
        peer_added = false;
    }

    memcpy(hub_mac, mac_addr, ESP_NOW_ETH_ALEN);

    // 添加新的对等设备
    esp_now_peer_info_t peer = {0};
    memcpy(peer.peer_addr, hub_mac, ESP_NOW_ETH_ALEN);
    peer.channel = ESPNOW_WIFI_CHANNEL;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;

    esp_err_t ret = esp_now_add_peer(&peer);
    if (ret == ESP_OK) {
        peer_added = true;
        ESP_LOGI(TAG, "更新中心设备MAC: %02X:%02X:%02X:%02X:%02X:%02X",
                 hub_mac[0], hub_mac[1], hub_mac[2], hub_mac[3], hub_mac[4], hub_mac[5]);
    }

    return ret;
}
