#ifndef MPU6500_DRIVER_H
#define MPU6500_DRIVER_H

#include <stdint.h>
#include "esp_err.h"

// MPU6500寄存器定义
#define MPU6500_WHO_AM_I        0x75
#define MPU6500_PWR_MGMT_1      0x6B
#define MPU6500_PWR_MGMT_2      0x6C
#define MPU6500_ACCEL_CONFIG    0x1C
#define MPU6500_ACCEL_XOUT_H    0x3B
#define MPU6500_GYRO_CONFIG     0x1B

// 加速度计量程
typedef enum {
    ACCEL_FS_2G = 0,
    ACCEL_FS_4G,
    ACCEL_FS_8G,
    ACCEL_FS_16G
} mpu6500_accel_fs_t;

// 加速度数据结构
typedef struct {
    float x;
    float y;
    float z;
} mpu6500_accel_t;

/**
 * @brief 初始化I2C总线
 */
esp_err_t mpu6500_i2c_init(void);

/**
 * @brief 初始化MPU6500传感器
 */
esp_err_t mpu6500_init(void);

/**
 * @brief 读取加速度数据
 *
 * @param accel 加速度数据输出
 * @return esp_err_t
 */
esp_err_t mpu6500_read_accel(mpu6500_accel_t *accel);

/**
 * @brief 设置加速度计量程
 *
 * @param fs 量程选择
 * @return esp_err_t
 */
esp_err_t mpu6500_set_accel_fs(mpu6500_accel_fs_t fs);

#endif // MPU6500_DRIVER_H
