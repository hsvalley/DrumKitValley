#ifndef ESPNOW_SENDER_H
#define ESPNOW_SENDER_H

#include <stdint.h>
#include "esp_err.h"
#include "esp_timer.h"

// ESP-NOW数据包结构（简化版：只包含方向和力度）
typedef struct {
    uint8_t velocity;         // 击打力度
    uint8_t angle;        // 运动方向, 0-180度,与重力矢量的夹角

} __attribute__((packed)) espnow_drum_event_t;

/**
 * @brief 初始化ESP-NOW发送器
 *
 * @param hub_mac_addr 中心设备MAC地址（6字节）
 * @return esp_err_t
 */
esp_err_t espnow_sender_init(const uint8_t *hub_mac_addr);

/**
 * @brief 发送击鼓事件
 *
 * @param direction 运动方向
 * @param velocity 力度
 * @return esp_err_t
 */
esp_err_t espnow_send_drum_event(uint8_t velocity, uint8_t angle);

/**
 * @brief 设置中心设备MAC地址
 *
 * @param mac_addr MAC地址（6字节）
 * @return esp_err_t
 */
esp_err_t espnow_set_hub_mac(const uint8_t *mac_addr);

#endif // ESPNOW_SENDER_H
