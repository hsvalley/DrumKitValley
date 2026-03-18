#ifndef ESPNOW_RECEIVER_H
#define ESPNOW_RECEIVER_H

#include <stdint.h>
#include <esp_err.h>

// ESP-NOW数据包结构（简化版：只包含方向和力度）
typedef struct {
    uint8_t direction;        // 运动方向（向下、向上或横向）
    uint8_t velocity;         // 击打力度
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
