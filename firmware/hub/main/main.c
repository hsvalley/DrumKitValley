#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "driver/gpio.h"
#include "wifi_ap.h"
#include "espnow_receiver.h"
#include "audio_mixer.h"
#include "i2s_output.h"
#include "tcp_server.h"
#include "config_manager.h"
#include "sound_bank.h"

#define CONFIG_MODE_GPIO 10  // 配置模式检测引脚

static const char *TAG = "MAIN";

// 全局变量
system_config_t g_config;
audio_mixer_t g_mixer;
bool g_config_mode = false;

/**
 * @brief ESP-NOW接收回调
 */
static void drum_event_callback(const uint8_t *mac_addr, const espnow_drum_event_t *event)
{
    // 将MAC地址转换为字符串格式
    char mac_str[18];
    snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);

    ESP_LOGI(TAG, "收到击鼓事件 - MAC:%s, 方向:%d, 力度:%d",
             mac_str, event->direction, event->velocity);

    // 查找设备配置
    device_config_t *device = NULL;
    for (int i = 0; i < g_config.device_count; i++) {
        if (strcasecmp(g_config.devices[i].mac, mac_str) == 0) {
            device = &g_config.devices[i];
            break;
        }
    }

    if (device == NULL) {
        ESP_LOGW(TAG, "未找到设备配置，MAC: %s", mac_str);
        return;
    }

    // 根据方向选择鼓类型
    uint8_t drum_type;
    switch (event->direction) {
        case 0: // 向下
            drum_type = device->drum_type_down;
            break;
        case 1: // 向上
            drum_type = device->drum_type_up;
            break;
        case 2: // 横向
            drum_type = device->drum_type_horiz;
            break;
        default:
            ESP_LOGW(TAG, "未知方向: %d", event->direction);
            return;
    }

    ESP_LOGI(TAG, "设备:%s, 方向:%d -> 鼓类型:%d", device->name, event->direction, drum_type);

    // 获取音频数据
    uint32_t length;
    const int16_t *audio_data = sound_bank_get_audio(g_config.preset_id,
                                                     drum_type,
                                                     &length);

    // 触发声音
    audio_mixer_trigger_sound(&g_mixer, audio_data, length, event->velocity);
}

/**
 * @brief 音频输出任务
 */
static void audio_output_task(void *pvParameters)
{
    int16_t output_buffer[BUFFER_SIZE];
    size_t bytes_written;

    ESP_LOGI(TAG, "音频输出任务启动");

    while (1) {
        // 处理混音
        audio_mixer_process(&g_mixer, output_buffer, BUFFER_SIZE);

        // 输出到I2S
        esp_err_t ret = i2s_output_write(output_buffer, BUFFER_SIZE, &bytes_written);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "I2S写入失败");
        }

        // 控制输出速率
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== DrumKit Hub 启动 ===");

    // 配置GPIO10为输入，带上拉
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << CONFIG_MODE_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    // 读取GPIO10状态，低电平=配置模式，高电平=正常运行模式
    int gpio_level = gpio_get_level(CONFIG_MODE_GPIO);
    g_config_mode = (gpio_level == 0);

    ESP_LOGI(TAG, "GPIO10状态: %d, 模式: %s", gpio_level, config_mode ? "配置模式" : "正常运行模式");

    // 初始化配置管理器
    ESP_ERROR_CHECK(config_manager_init());

    // 加载配置
    config_load(&g_config);

    // 初始化音频混音器
    audio_mixer_init(&g_mixer);
    audio_mixer_set_volume(&g_mixer, g_config.master_volume);

    // 初始化I2S输出
    ESP_ERROR_CHECK(i2s_output_init());

    if (g_config_mode) {
        // 配置模式：启动WiFi AP和TCP服务器
        ESP_LOGI(TAG, "启动配置模式...");

        // 初始化WiFi AP
        ESP_ERROR_CHECK(wifi_ap_init());

        // 获取WiFi信道
        uint8_t channel;
        wifi_ap_get_channel(&channel);
        ESP_LOGI(TAG, "WiFi信道: %d", channel);

        // 初始化ESP-NOW接收器
        ESP_ERROR_CHECK(espnow_receiver_init(drum_event_callback));

        // 初始化TCP服务器
        ESP_ERROR_CHECK(tcp_server_init());

        ESP_LOGI(TAG, "配置模式已启动 - WiFi AP和TCP服务器运行中");
    } else {
        // 正常运行模式：只启动ESP-NOW
        ESP_LOGI(TAG, "启动正常运行模式...");

        // 初始化WiFi（仅用于ESP-NOW，不启动AP）
        ESP_ERROR_CHECK(wifi_ap_init());

        // 获取WiFi信道
        uint8_t channel;
        wifi_ap_get_channel(&channel);
        ESP_LOGI(TAG, "WiFi信道: %d", channel);

        // 初始化ESP-NOW接收器
        ESP_ERROR_CHECK(espnow_receiver_init(drum_event_callback));

        ESP_LOGI(TAG, "正常运行模式已启动 - 仅ESP-NOW运行");
    }

    ESP_LOGI(TAG, "所有模块初始化完成");
    ESP_LOGI(TAG, "当前配置 - 音量:%d%%, 音色组:%d, 设备数:%d",
             g_config.master_volume, g_config.preset_id, g_config.device_count);

    // 创建音频输出任务
    xTaskCreate(audio_output_task, "audio_output", 4096, NULL, 10, NULL);

    ESP_LOGI(TAG, "系统运行中...");
}
