#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

// I2C配置
// MPU6500 的 SDA/SCL 接在 ESP32-C3 的【芯片引脚】pin9 / pin10 上：
//   chip pin9  = MTMS = GPIO4  -> SDA
//   chip pin10 = MTDI = GPIO5  -> SCL
// 注意区分"芯片引脚号"和"GPIO 编号"：ESP32-C3 的 JTAG 四脚依次是
//   MTMS=GPIO4 / MTDI=GPIO5 / MTCK=GPIO6 / MTDO=GPIO7
// 曾经按 GPIO8/GPIO9 去理解，实测总线上扫不到任何器件，是误读。
#define I2C_MASTER_SCL_IO           5
#define I2C_MASTER_SDA_IO           4
#define I2C_MASTER_NUM              0
#define I2C_MASTER_FREQ_HZ          400000
#define I2C_MASTER_TX_BUF_DISABLE   0
#define I2C_MASTER_RX_BUF_DISABLE   0
#define I2C_MASTER_TIMEOUT_MS       1000

// MPU6500配置
#define MPU6500_SENSOR_ADDR         0x68
#define MPU6500_WHO_AM_I_REG        0x75
#define MPU6500_PWR_MGMT_1_REG      0x6B
#define MPU6500_ACCEL_XOUT_H        0x3B

// 击鼓检测配置
#define ACCEL_THRESHOLD             1.5f    // 加速度阈值（g）
#define DEBOUNCE_TIME_MS            150      // 防抖时间/反向检测时间（毫秒）
#define VELOCITY_MAX_ACCEL          8.0f    // 最大加速度映射
#define SAMPLE_RATE_HZ              100     // 采样率

// 设备配置
#define DEVICE_ID                   1       // 设备ID（需要配对时修改）
#define DRUM_TYPE                   0       // 鼓类型（0=Kick,1=Snare,2=OpenHat,3=HiHat,4=Tom,5=Crash）

// ESP-NOW配置
#define ESPNOW_WIFI_CHANNEL         1       // WiFi信道
#define ESPNOW_SEND_RETRY           3       // 发送重试次数

// 电池监测配置
#define BATTERY_ADC_CHANNEL         0       // ADC通道
#define BATTERY_SAMPLE_INTERVAL_MS  60000   // 采样间隔（1分钟）

#endif // CONFIG_H
