#include "espnow_receiver.h"
#include <esp_log.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <string.h>

static const char *TAG = "ESPNOW_RECEIVER";
static espnow_recv_callback_t recv_callback = NULL;

/**
 * @brief ESP-NOW接收回调
 */
static void espnow_recv_cb(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len)
{
    if (len != sizeof(espnow_drum_event_t)) {
        ESP_LOGW(TAG, "接收到无效数据包，长度: %d", len);
        return;
    }

    espnow_drum_event_t event;
    memcpy(&event, data, sizeof(event));

    const uint8_t *mac = recv_info->src_addr;
 //   ESP_LOGI(TAG, "接收击鼓事件 - MAC:%02X:%02X:%02X:%02X:%02X:%02X, 方向:%d, 力度:%d",
            //  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5],
            //  event.direction, event.velocity);

    // 调用回调函数，传递MAC地址
    if (recv_callback) {
        recv_callback(mac, &event);
    }
}

esp_err_t espnow_receiver_init(espnow_recv_callback_t callback)
{
    recv_callback = callback;

    // 初始化ESP-NOW
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(espnow_recv_cb));

    ESP_LOGI(TAG, "ESP-NOW接收器初始化成功");
    return ESP_OK;
}
