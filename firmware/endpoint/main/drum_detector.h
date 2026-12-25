#ifndef DRUM_DETECTOR_H
#define DRUM_DETECTOR_H

#include <stdint.h>
#include <stdbool.h>
#include "mpu6500_driver.h"

// 击打方向类型
typedef enum {
    DRUM_DIR_DOWN = 0,      // 向下击打（与重力同向，0-45度）
    DRUM_DIR_HORIZONTAL,    // 水平击打（45-135度）
    DRUM_DIR_UP,            // 向上击打（与重力反向，135-180度）
    DRUM_DIR_UNKNOWN        // 未知方向
} drum_direction_t;

// 重力估计器结构
typedef struct {
    float gx, gy, gz;  // 估计的重力矢量
    float alpha;       // 低通滤波系数（0.95-0.98）
} gravity_estimator_t;

// 击鼓检测器结构
typedef struct {
    float accel_threshold;      // 加速度阈值
    uint32_t last_trigger_time; // 上次触发时间
 //   float peak_accel;           // 峰值加速度
    uint32_t debounce_time_ms;  // 防抖时间

    gravity_estimator_t gravity_est; // 重力估计器

    int state; // 状态机状态 (0=等待触发, 1=正向开始, 2=正向峰值结束, 3=反向开始)
    drum_direction_t direction; // 击打方向

    float peak_magnitude; // 第一个峰值加速度
    mpu6500_accel_t peak_accel;
     uint32_t trigger_time; // 第一个触发时间  

    // float peak_magnitude_1; // 第一个峰值加速度
    // mpu6500_accel_t peak_accel_1;
    //  uint32_t trigger_time_1; // 第一个触发时间  

    // float peak_magnitude_2; // 第二个峰值加速度
    // mpu6500_accel_t peak_accel_2;
    // uint32_t trigger_time_2; // 第二个触发时间

    // float valley_accel; // 谷值的加速度

} drum_detector_t;

/**
 * @brief 初始化击鼓检测器
 *
 * @param detector 检测器实例
 * @param threshold 加速度阈值（g）
 * @param debounce_ms 防抖时间（毫秒）
 */
void drum_detector_init(drum_detector_t *detector, float threshold, uint32_t debounce_ms);

/**
 * @brief 去除重力分量，获取线性加速度
 *
 * @param detector 检测器实例
 * @param accel 原始加速度数据
 * @param linear_accel 输出线性加速度
 */
void drum_detector_remove_gravity(drum_detector_t *detector,
                                  const mpu6500_accel_t *accel,
                                  mpu6500_accel_t *linear_accel);

/**
 * @brief 检测击鼓事件（带方向信息）
 *
 * @param detector 检测器实例
 * @param accel 加速度数据
 * @param velocity 输出力度值（0-127）
 * @param direction 输出击打方向
 * @return true 检测到击打
 * @return false 未检测到击打
 */
bool drum_detector_detect_with_direction(drum_detector_t *detector,
                                         const mpu6500_accel_t *accel,
                                         uint8_t *ret_velocity,
                                         uint8_t *ret_angle);

/**
 * @brief 计算击打方向与重力的夹角
 *
 * @param linear_accel 线性加速度（已去除重力）
 * @param gravity 重力矢量
 * @return float 夹角（度数，0-180）
 */
float drum_detector_calculate_angle(const mpu6500_accel_t *linear_accel,
                                    const mpu6500_accel_t *gravity);

/**
 * @brief 根据夹角判断击打方向
 *
 * @param angle 夹角（度数）
 * @return drum_direction_t 击打方向
 */
drum_direction_t drum_detector_classify_direction(float angle);

/**
 * @brief 计算加速度幅值
 *
 * @param accel 加速度数据
 * @return float 幅值（g）
 */
float drum_detector_magnitude(const mpu6500_accel_t *accel);

/**
 * @brief 将加速度映射到MIDI velocity
 *
 * @param magnitude 加速度幅值
 * @param threshold 阈值
 * @param max_accel 最大加速度
 * @return uint8_t velocity值（0-127）
 */
uint8_t drum_detector_calculate_velocity(float magnitude, float threshold, float max_accel);

#define DETECT_STATE_NULL              0
#define DETECT_STATE_WAIT_PEAK         1
#define DETECT_STATE_GOT_PEAK          2
#define DETECT_STATE_GOT_REVERSE       3
#endif // DRUM_DETECTOR_H
