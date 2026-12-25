#ifndef I2S_OUTPUT_H
#define I2S_OUTPUT_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "driver/gpio.h"

// I2S引脚定义
// 连接到 MS7126 DAC：LRC / BCK / DATA
// MCLK 由外部 12.288MHz 晶振提供，ESP32 不输出 MCLK
#define I2S_LRC_PIN     GPIO_NUM_9
#define I2S_BCK_PIN     GPIO_NUM_10
#define I2S_DATA_PIN    GPIO_NUM_11

// I2S配置
// 采样率 48000Hz：外部 MCLK = 12.288MHz = 256 × 48kHz，
// 数据手册 9.3 节要求 Fs=48kHz、MCLK=256*Fs
#define I2S_SAMPLE_RATE 48000

/**
 * @brief 初始化I2S输出
 */
esp_err_t i2s_output_init(void);

/**
 * @brief 写入音频数据到I2S
 *
 * @param data 音频数据（int32_t，24bit 数据左对齐于 32bit 槽位）
 * @param samples 采样数
 * @param bytes_written 实际写入字节数
 * @return esp_err_t
 */
esp_err_t i2s_output_write(const int32_t *data, size_t samples, size_t *bytes_written);

/**
 * @brief 反初始化I2S
 */
esp_err_t i2s_output_deinit(void);

#endif // I2S_OUTPUT_H
