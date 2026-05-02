#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "mpu6500_driver.h"
#include "drum_detector.h"
#include "espnow_sender.h"
#include "config.h"

static const char *TAG = "MAIN";

// 中心设备MAC地址（需要根据实际情况修改）
static uint8_t hub_mac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; // 广播地址，实际使用时需要配对

// 电池电量（简化实现，实际需要ADC读取）
static uint8_t battery_level = 100;

/**
 * @brief 主任务：读取传感器并检测击鼓
 */
static void drum_task(void *pvParameters)
{
    drum_detector_t detector;
    drum_detector_init(&detector, ACCEL_THRESHOLD, DEBOUNCE_TIME_MS);

    mpu6500_accel_t accel;
    uint8_t velocity;
    uint8_t angle;

    ESP_LOGI(TAG, "击鼓检测任务启动");

    while (1) {
        // 读取加速度数据
        esp_err_t ret = mpu6500_read_accel(&accel);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "读取加速度失败");
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        // 检测击鼓（带方向）
        if (drum_detector_detect_with_direction(&detector, &accel, &velocity, &angle)) {
            // 发送击鼓事件
            ret = espnow_send_drum_event(velocity, angle);
            // if (ret != ESP_OK) {
            //     ESP_LOGE(TAG, "发送击鼓事件失败");
            // } else {
            //     ESP_LOGI(TAG, "已发送击鼓事件 - 方向:%d, 力度:%d",
            //              direction, velocity);
            // }
        }

        // 采样延迟
        vTaskDelay(pdMS_TO_TICKS(1000 / SAMPLE_RATE_HZ));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== DrumKit Endpoint 启动 ===");
    ESP_LOGI(TAG, "设备ID: %d", DEVICE_ID);
    ESP_LOGI(TAG, "鼓类型: %d", DRUM_TYPE);

    // 初始化I2C
    ESP_ERROR_CHECK(mpu6500_i2c_init());

    // 初始化MPU6500
    ESP_ERROR_CHECK(mpu6500_init());

    vTaskDelay(pdMS_TO_TICKS(1000));

    // 初始化ESP-NOW
    ESP_ERROR_CHECK(espnow_sender_init(hub_mac));

    ESP_LOGI(TAG, "所有模块初始化完成");

    // 创建击鼓检测任务
    xTaskCreate(drum_task, "drum_task", 4096, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "系统运行中...");
}
