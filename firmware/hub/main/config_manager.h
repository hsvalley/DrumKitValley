#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <stdint.h>
#include "esp_err.h"

#define MAX_DEVICES 8

// 设备配置
typedef struct {
    uint8_t device_id;
    uint8_t sensitivity;
    uint8_t drum_type_down;   // 向下运动时的鼓类型
    uint8_t drum_type_up;     // 向上运动时的鼓类型
    uint8_t drum_type_horiz;  // 横向运动时的鼓类型
    char mac[18];
    char name[32];
} device_config_t;

// 系统配置
typedef struct {
    uint8_t master_volume;
    uint8_t preset_id;
    device_config_t devices[MAX_DEVICES];
    uint8_t device_count;
} system_config_t;

/**
 * @brief 初始化配置管理器
 */
esp_err_t config_manager_init(void);

/**
 * @brief 加载配置
 */
esp_err_t config_load(system_config_t *config);

/**
 * @brief 保存配置
 */
esp_err_t config_save(const system_config_t *config);

/**
 * @brief 设置默认配置
 */
void config_set_default(system_config_t *config);

#endif // CONFIG_MANAGER_H
