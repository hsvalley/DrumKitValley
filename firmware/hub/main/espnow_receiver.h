#ifndef ESPNOW_RECEIVER_H
#define ESPNOW_RECEIVER_H

#include <stdint.h>
#include <esp_err.h>

// ESP-NOW数据包结构（简化版：只包含方向和力度）
typedef struct {
    uint8_t velocity;         // 击打力度    
    uint8_t angle;        // 运动方向, 0-180度,与重力矢量的夹角

} __attribute__((packed)) espnow_drum_event_t;

// 接收回调函数类型
typedef void (*espnow_recv_callback_t)(const uint8_t *mac_addr, const espnow_drum_event_t *event);

/**
 * @brief 初始化ESP-NOW接收器
 *
 * @param callback 接收回调函数
 * @return esp_err_t
 */
esp_err_t espnow_receiver_init(espnow_recv_callback_t callback);

#endif // ESPNOW_RECEIVER_H
