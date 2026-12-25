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

// 诊断开关：置 1 时跳过 WiFi / ESP-NOW 初始化。
// 目的：去掉 RF 校准那一下电流尖峰（中心设备最后就是被它打穿 BOD 的），
// 用于判断"端口反复上下"到底是无线初始化时掉电、还是别的原因。
// 注意：置 1 时端点不会发送击鼓事件。
#define SKIP_WIFI_INIT   0

// 诊断开关：置 1 时枚举 I2C 引脚组合，找出 MPU6500 实际挂在哪一对引脚上。
// 已确认引脚为 SDA=GPIO4 / SCL=GPIO5（芯片 pin9/pin10 = MTMS/MTDI），故置 0。
#define I2C_PIN_SWEEP    0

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
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "发送击鼓事件失败");
            } else {
                ESP_LOGI(TAG, "已发送击鼓事件 - 角度:%d, 力度:%d",
                         angle, velocity);
            }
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

    // 注意：这里刻意不使用 ESP_ERROR_CHECK。
    // 原来任何一步失败都会 abort -> 无限重启，USB CDC 串口反复上下，根本看不到日志。
    // 现在改为打印原因后继续运行，便于定位问题。
    esp_err_t err;

    // 初始化I2C
    err = mpu6500_i2c_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C 初始化失败: %s", esp_err_to_name(err));
    }

    // 诊断：扫描总线，看 MPU6500 到底在不在、地址是多少
    mpu6500_i2c_scan();

#if I2C_PIN_SWEEP
    // 诊断：当前配置的引脚上扫不到器件时，枚举引脚组合把它找出来。
    // 找到后把结果写进 config.h，并把 I2C_PIN_SWEEP 置 0。
    mpu6500_i2c_find_pins();
    mpu6500_i2c_init();   // 恢复 config.h 里的引脚配置
#endif

    // 初始化MPU6500
    err = mpu6500_init();
    esp_err_t sensor_err = err;

    vTaskDelay(pdMS_TO_TICKS(1000));

#if SKIP_WIFI_INIT
    ESP_LOGW(TAG, "诊断模式：跳过 WiFi / ESP-NOW 初始化");
#else
    // 初始化ESP-NOW
    err = espnow_sender_init(hub_mac);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ESP-NOW 初始化失败: %s", esp_err_to_name(err));
    }
#endif

    ESP_LOGI(TAG, "所有模块初始化完成");

    // 创建击鼓检测任务
    if (sensor_err == ESP_OK) {
        xTaskCreate(drum_task, "drum_task", 4096, NULL, 5, NULL);
    } else {
        ESP_LOGW(TAG, "MPU6500 不可用，跳过击鼓检测任务");
    }

    ESP_LOGI(TAG, "系统运行中...");
}
