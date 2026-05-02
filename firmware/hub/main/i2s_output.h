#ifndef I2S_OUTPUT_H
#define I2S_OUTPUT_H

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "driver/gpio.h"

// I2S引脚定义
#define I2S_BCK_PIN     GPIO_NUM_16
#define I2S_WS_PIN      GPIO_NUM_15
#define I2S_DATA_PIN    GPIO_NUM_17

// I2S配置
#define I2S_SAMPLE_RATE 44100

/**
 * @brief 初始化I2S输出
 */
esp_err_t i2s_output_init(void);

/**
 * @brief 写入音频数据到I2S
 *
 * @param data 音频数据
 * @param samples 采样数
 * @param bytes_written 实际写入字节数
 * @return esp_err_t
 */
esp_err_t i2s_output_write(const int16_t *data, size_t samples, size_t *bytes_written);

/**
 * @brief 反初始化I2S
 */
esp_err_t i2s_output_deinit(void);

#endif // I2S_OUTPUT_H
