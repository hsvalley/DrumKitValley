#include "mpu6500_driver.h"
#include "config.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "MPU6500";

static float accel_scale = 16384.0f; // 默认±2g

/**
 * @brief 写入MPU6500寄存器
 */
static esp_err_t mpu6500_write_reg(uint8_t reg, uint8_t data)
{
    uint8_t write_buf[2] = {reg, data};
    return i2c_master_write_to_device(I2C_MASTER_NUM, MPU6500_SENSOR_ADDR,
                                     write_buf, sizeof(write_buf),
                                     I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

/**
 * @brief 读取MPU6500寄存器
 */
static esp_err_t mpu6500_read_reg(uint8_t reg, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, MPU6500_SENSOR_ADDR,
                                       &reg, 1, data, len,
                                       I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

esp_err_t mpu6500_i2c_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C参数配置失败");
        return err;
    }

    err = i2c_driver_install(I2C_MASTER_NUM, conf.mode,
                            I2C_MASTER_RX_BUF_DISABLE,
                            I2C_MASTER_TX_BUF_DISABLE, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C驱动安装失败");
        return err;
    }

    ESP_LOGI(TAG, "I2C初始化成功");
    return ESP_OK;
}

esp_err_t mpu6500_init(void)
{
    esp_err_t err;
    uint8_t who_am_i;

    // 读取WHO_AM_I寄存器验证设备
    err = mpu6500_read_reg(MPU6500_WHO_AM_I, &who_am_i, 1);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "读取WHO_AM_I失败");
        return err;
    }

    ESP_LOGI(TAG, "WHO_AM_I: 0x%02X", who_am_i);
    if (who_am_i != 0x70) {
        ESP_LOGE(TAG, "MPU6500设备ID不匹配");
        return ESP_ERR_NOT_FOUND;
    }

    // 复位设备
    err = mpu6500_write_reg(MPU6500_PWR_MGMT_1, 0x80);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(100));

    // 唤醒设备
    err = mpu6500_write_reg(MPU6500_PWR_MGMT_1, 0x00);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(10));

    // 设置加速度计量程为±8g
    err = mpu6500_set_accel_fs(ACCEL_FS_8G);
    if (err != ESP_OK) return err;

    ESP_LOGI(TAG, "MPU6500初始化成功");
    return ESP_OK;
}

esp_err_t mpu6500_set_accel_fs(mpu6500_accel_fs_t fs)
{
    esp_err_t err = mpu6500_write_reg(MPU6500_ACCEL_CONFIG, fs << 3);
    if (err != ESP_OK) return err;

    // 更新缩放因子
    switch (fs) {
        case ACCEL_FS_2G:  accel_scale = 16384.0f; break;
        case ACCEL_FS_4G:  accel_scale = 8192.0f;  break;
        case ACCEL_FS_8G:  accel_scale = 4096.0f;  break;
        case ACCEL_FS_16G: accel_scale = 2048.0f;  break;
    }

    return ESP_OK;
}

esp_err_t mpu6500_read_accel(mpu6500_accel_t *accel)
{
    uint8_t data[6];
    esp_err_t err = mpu6500_read_reg(MPU6500_ACCEL_XOUT_H, data, 6);
    if (err != ESP_OK) {
        return err;
    }

    // 组合高低字节
    int16_t raw_x = (int16_t)((data[0] << 8) | data[1]);
    int16_t raw_y = (int16_t)((data[2] << 8) | data[3]);
    int16_t raw_z = (int16_t)((data[4] << 8) | data[5]);

    // 转换为g单位
    accel->x = (float)raw_x / accel_scale;
    accel->y = (float)raw_y / accel_scale;
    accel->z = (float)raw_z / accel_scale;

    return ESP_OK;
}
