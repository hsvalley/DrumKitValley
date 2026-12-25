#ifndef MS7126_H
#define MS7126_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"

// MS7126 控制引脚
// I2C 接口用于配置 DAC 的工作模式（音频格式、上电、静音等）
#define MS7126_I2C_SDA_PIN    GPIO_NUM_42
#define MS7126_I2C_SCL_PIN    GPIO_NUM_41
#define MS7126_RSTN_PIN       GPIO_NUM_40   // 低有效复位

// I2C 从机地址（7-bit，不含读写位）
// 依据 MS7126_Datasheet_V1.0 数据手册 6.2 节：7 位地址为 0x40。
#define MS7126_I2C_ADDR       0x40

/**
 * @brief 初始化 MS7126 DAC
 *
 * 完成：I2C 总线配置 -> 硬件复位 -> 写入寄存器初始化序列。
 * 初始化完成后 DAC 保持静音状态，等待 RF 校准完成后再调用 ms7126_set_mute(false)
 * 解除静音，避免上电瞬间产生杂音。
 *
 * @return esp_err_t
 */
esp_err_t ms7126_init(void);

/**
 * @brief 静音 / 解除静音
 *
 * @param mute true 静音，false 解除静音
 * @return esp_err_t
 */
esp_err_t ms7126_set_mute(bool mute);

/**
 * @brief 反初始化 MS7126（释放 I2C 资源）
 */
esp_err_t ms7126_deinit(void);

#endif // MS7126_H
