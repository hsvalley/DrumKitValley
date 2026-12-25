#include "drum_detector.h"
#include "config.h"
#include <math.h>
#include "esp_timer.h"
#include "esp_log.h"

static const char *TAG = "DRUM_DETECTOR";

void drum_detector_init(drum_detector_t *detector, float threshold, uint32_t debounce_ms)
{
    detector->accel_threshold = threshold;
    detector->debounce_time_ms = debounce_ms;
    detector->last_trigger_time = 0;
    // detector->peak_accel = 0.0f;

    // 初始化重力估计器
    detector->gravity_est.gx = 0.0f;
    detector->gravity_est.gy = 0.0f;
    detector->gravity_est.gz = 1.0f;  // 假设初始Z轴向上
    detector->gravity_est.alpha = 0.9f;  // 低通滤波系数

    detector->state = 0;
    detector->peak_magnitude = 0.0f;
    // detector->peak_magnitude_2 = 0.0f;
    detector->trigger_time = 0;
    // detector->trigger_time_2 = 0;
}

void drum_detector_remove_gravity(drum_detector_t *detector,
                                  const mpu6500_accel_t *accel,
                                  mpu6500_accel_t *linear_accel)
{
    gravity_estimator_t *ge = &detector->gravity_est;
    gravity_estimator_t ge_new;

    float magnitude_i = sqrtf(accel->x * accel->x + accel->y * accel->y + accel->z * accel->z);

    if (magnitude_i > 0.8f && magnitude_i <1.2f) {
        // 低通滤波估计重力矢量
        ge_new.gx = ge->alpha * ge->gx + (1.0f - ge->alpha) * accel->x;
        ge_new.gy = ge->alpha * ge->gy + (1.0f - ge->alpha) * accel->y;
        ge_new.gz = ge->alpha * ge->gz + (1.0f - ge->alpha) * accel->z;
        float magnitude_new = sqrtf(ge_new.gx * ge_new.gx + ge_new.gy * ge_new.gy + ge_new.gz * ge_new.gz);
    
        ge->gx = ge_new.gx / magnitude_new;
        ge->gy = ge_new.gy / magnitude_new;
        ge->gz = ge_new.gz / magnitude_new;
    }

    // 去除重力分量，得到线性加速度
    linear_accel->x = accel->x - ge->gx;
    linear_accel->y = accel->y - ge->gy;
    linear_accel->z = accel->z - ge->gz;
}

float drum_detector_magnitude(const mpu6500_accel_t *accel)
{
    return sqrtf(accel->x * accel->x + accel->y * accel->y + accel->z * accel->z);
}

float drum_detector_calculate_angle(const mpu6500_accel_t *linear_accel,
                                    const mpu6500_accel_t *gravity)
{
    // 计算点积
    float dot = linear_accel->x * gravity->x +
                linear_accel->y * gravity->y +
                linear_accel->z * gravity->z;

    // 计算模长
    float mag_linear = drum_detector_magnitude(linear_accel);
    float mag_gravity = drum_detector_magnitude(gravity);

    // 避免除零
    if (mag_linear < 0.01f || mag_gravity < 0.01f) {
        return 0.0f;
    }

    // 计算夹角的余弦值
    float cos_angle = dot / (mag_linear * mag_gravity);

    // 限制范围到[-1, 1]，避免浮点误差
    if (cos_angle > 1.0f) cos_angle = 1.0f;
    if (cos_angle < -1.0f) cos_angle = -1.0f;

    // 转换为角度（弧度转度数）
    float angle_rad = acosf(cos_angle);
    float angle_deg = angle_rad * 180.0f / M_PI;

    return angle_deg;
}

drum_direction_t drum_detector_classify_direction(float angle)
{
    if (angle < 45.0f) {
        return DRUM_DIR_DOWN;       // 0-45度：向下
    } else if (angle < 135.0f) {
        return DRUM_DIR_HORIZONTAL; // 45-135度：水平
    } else {
        return DRUM_DIR_UP;         // 135-180度：向上
    }
}

drum_direction_t drum_detector_classify_direction1(float angle, bool is_horizontal)
{
    if (is_horizontal) {
        if (angle < 30.0f) {
            return DRUM_DIR_DOWN;       // 0-45度：向下
        } else if (angle < 150.0f) {
            return DRUM_DIR_HORIZONTAL; // 45-135度：水平
        } else {
            return DRUM_DIR_UP;         // 135-180度：向上
        }    
    } else {
        if (angle < 60.0f) {
            return DRUM_DIR_DOWN;       // 0-45度：向下
        } else if (angle < 120.0f) {
            return DRUM_DIR_HORIZONTAL; // 45-135度：水平
        } else {
            return DRUM_DIR_UP;         // 135-180度：向上
        }
    }
}

uint8_t drum_detector_calculate_velocity(float magnitude, float threshold, float max_accel)
{
    if (magnitude <= threshold) {
        return 0;
    }

    // 线性映射到32-127
    float normalized = (magnitude - threshold) / (max_accel - threshold);

    // 限制范围
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;

    return (uint8_t)(32 + normalized * 95.0f);
}

bool drum_detector_detect_with_direction(drum_detector_t *detector,
                                         const mpu6500_accel_t *accel,
                                         uint8_t *ret_velocity,
                                         uint8_t *ret_angle)
{
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000); // 转换为毫秒

    // 去除重力分量
    mpu6500_accel_t linear_accel;
    drum_detector_remove_gravity(detector, accel, &linear_accel);

    // 计算线性加速度幅值
    float magnitude = drum_detector_magnitude(&linear_accel);

    // 计算击打方向
    mpu6500_accel_t gravity1 = {
        .x = detector->gravity_est.gx,
        .y = detector->gravity_est.gy,
        .z = detector->gravity_est.gz
    };
 
    // if (magnitude > 0.5f) {
    //     ESP_LOGI(TAG, "Time %d 状态 %d, 输入幅值: %.2f g, 角度: %.1f",
    //         now, detector->state, magnitude, angle);
    // }

    if (detector->state == DETECT_STATE_NULL) {
        if (magnitude > detector->accel_threshold) {
            detector->state = DETECT_STATE_WAIT_PEAK;
            detector->peak_accel = linear_accel;
            detector->peak_magnitude = magnitude;
            detector->trigger_time = now;

            float angle = drum_detector_calculate_angle(&linear_accel, &gravity1);

            detector->direction = drum_detector_classify_direction(angle);
            ESP_LOGW(TAG, "Time %d 状态 %d, 输入幅值: %.2f g, 角度: %.1f, 方向: %s",
                now, detector->state, magnitude, angle,
                detector->direction == DRUM_DIR_DOWN ? "向下" : (detector->direction == DRUM_DIR_HORIZONTAL ? "水平" : "向上"));
            // ESP_LOGI(TAG, "重力 x %.2f  y %.2f  z %.2f, 幅值 %.2f g", 
            //     gravity1.x, gravity1.y, gravity1.z, drum_detector_magnitude(&gravity1));
            
            return false;
        }
    } else if (detector->state == DETECT_STATE_WAIT_PEAK) {
        //计算当前矢量与正向峰值的夹角
        float angle = drum_detector_calculate_angle(&linear_accel, &detector->peak_accel);
        ESP_LOGI(TAG, "Time %d 状态 %d, 输入 x %.2f  y %.2f  z %.2f, 幅值: %.2f g, 与正向峰值角度: %.1f",
           now, detector->state, linear_accel.x, linear_accel.y, linear_accel.z, magnitude, angle);

        magnitude = (detector->peak_magnitude + magnitude) / 2;

        if (angle < 45.0f && (magnitude > detector->peak_magnitude)) {
            // 方向同向，更新峰值
            if (magnitude > detector->peak_magnitude) {
                detector->peak_accel = linear_accel;
                detector->peak_magnitude = magnitude;
                detector->trigger_time = now;
                ESP_LOGI(TAG, "Time %d 状态 %d, 更新正向峰值，幅值: %.2f g, 角度: %.1f",
                    now, detector->state, magnitude, angle);
            }
            return false;
        } else {
             // 峰值结束，返回true, 并进入等待第二个峰值状态
            detector->state = DETECT_STATE_GOT_PEAK;
            ESP_LOGW(TAG, "状态 %d, 获取正向峰值，幅值: %.2f g, 角度: %.1f",
                detector->state, magnitude, angle);
            *ret_angle = drum_detector_calculate_angle(&linear_accel, &gravity1);
            *ret_velocity = drum_detector_calculate_velocity(detector->peak_magnitude,
                                                     detector->accel_threshold,
                                                     VELOCITY_MAX_ACCEL);
            return true; 
        }
    } else if (detector->state == DETECT_STATE_GOT_PEAK) {
        if (now - detector->trigger_time > detector->debounce_time_ms) {
            // 超过防抖时间仍未检测到反向加速度，重置状态
            detector->state = DETECT_STATE_NULL;
            ESP_LOGI(TAG, "Time %d 状态 %d, 超过防抖时间检测到反向加速度，重置状态", now, detector->state);

            return false;
        }
        //计算当前矢量与正向峰值的夹角
        float angle = drum_detector_calculate_angle(&linear_accel, &detector->peak_accel);
        ESP_LOGI(TAG, "Time %d 状态 %d, 输入 x %.2f  y %.2f  z %.2f, 幅值: %.2f g, 与正向峰值角度: %.1f",
           now, detector->state, linear_accel.x, linear_accel.y, linear_accel.z, magnitude, angle);

        if (angle > 135.0f && (magnitude > detector->accel_threshold)) {
            // 方向相反，更新峰值
            detector->state = DETECT_STATE_GOT_REVERSE;
            ESP_LOGW(TAG, "状态 %d, 获取反向加速度，幅值: %.2f g, 角度: %.1f",
                detector->state, magnitude, angle);
            return false; 
        }
    } else if (detector->state == DETECT_STATE_GOT_REVERSE) {
        if (now - detector->trigger_time > detector->debounce_time_ms) {
            // 超过防抖时间仍未检测到反向加速度结束，重置状态
            detector->state = DETECT_STATE_NULL;
            ESP_LOGW(TAG, "Time %d 状态 %d, 超过防抖时间检测到反向结束，重置状态", now, detector->state);
            detector->state = DETECT_STATE_NULL;
            return false;
        }
        //计算当前矢量与正向峰值的夹角
        float angle = drum_detector_calculate_angle(&linear_accel, &detector->peak_accel);
        ESP_LOGI(TAG, "Time %d 状态 %d, 输入幅值: %.2f g, 角度: %.1f",
           now, detector->state, magnitude, angle);

        if (angle < 135.0f || (magnitude < detector->accel_threshold * 0.8f)) {
            // 方向相反，更新峰值
            detector->state = DETECT_STATE_NULL;
            ESP_LOGW(TAG, "状态 %d, 反向信号结束，幅值: %.2f g, 角度: %.1f",
                detector->state, magnitude, angle);
            return false; 
        }
    }
    else 
    {
        //error state, reset
        ESP_LOGW(TAG, "Time %d 状态 %d, 错误状态，重置状态", now, detector->state);
        detector->state = 0;
    }
    return false;   
}
#if 0
    if (detector->state == 0) {
        if (magnitude > detector->accel_threshold) {
            detector->state = 1;
            detector->peak_accel_1 = magnitude;
            detector->trigger_time_1 = now;
            detector->direction = drum_detector_classify_direction(angle);
         ESP_LOGI(TAG, "Time %d 状态 %d, 输入幅值: %.2f g, 角度: %.1f, 方向: %s",
            now, detector->state, magnitude, angle,
            detector->direction == DRUM_DIR_DOWN ? "向下" : (detector->direction == DRUM_DIR_HORIZONTAL ? "水平" : "向上"));
        }
    } else {
        drum_direction_t direction1 = drum_detector_classify_direction1(angle, detector->direction == DRUM_DIR_HORIZONTAL);
        ESP_LOGI(TAG, "Time %d 状态 %d, 输入幅值: %.2f g, 角度: %.1f, 方向: %s",
            now, detector->state, magnitude, angle,
            direction1 == DRUM_DIR_DOWN ? "向下" : (direction1 == DRUM_DIR_HORIZONTAL ? "水平" : "向上"));

        if (detector->state == 1) {
            if (now - detector->trigger_time_1 > 100) {
                // 超过200ms仍未回落，重置状态
                ESP_LOGI(TAG, "Time %d 状态 %d, 超过100ms检测到波谷，重置状态", now, detector->state);
                detector->state = 0;
                return false;
            }

            // if (direction1 != detector->direction) {
            //     // 方向改变，可能是误触，重置状态
            //     ESP_LOGI(TAG, "Time %d 状态 %d, 方向改变，可能误触，重置状态", now, detector->state);
            //     detector->state = 0;
            //     return false;
            // }

            if (magnitude > detector->peak_accel_1) {
                detector->peak_accel_1 = magnitude;
                detector->trigger_time_1 = now;
                return false;
            }

            if (/*magnitude < detector->accel_threshold * 0.6f || */magnitude < detector->peak_accel_1 * 0.6f) {
                detector->valley_accel = magnitude;
                detector->state = 2;
                return false;
            } 
        } else if (detector->state == 2) {
            if (now - detector->trigger_time_1 > 200) {
                // 超过200ms仍未检测到第二次峰值，重置状态
                ESP_LOGI(TAG, "Time %d 状态 %d, 超过200ms未检测到第二次峰值，重置状态", now, detector->state);
                detector->state = 0;
                return false;
            }

            if (magnitude < detector->valley_accel) {
                detector->valley_accel = magnitude;
                return false;
            }

            if (magnitude > detector->accel_threshold &&
                magnitude > detector->valley_accel * 1.6 &&
                direction1 == 2 - detector->direction) {
                detector->state = 3;
                detector->peak_accel_2 = magnitude;
                detector->trigger_time_2 = now;
                return false;
            }
        } else if (detector->state == 3) {
            if (now - detector->trigger_time_1 > 200) {
                // 超过200ms仍未回落，重置状态
                ESP_LOGI(TAG, "Time %d 状态 %d, 第一个peak超过200ms未回落，重置状态", now, detector->state);
                if (now - detector->trigger_time_2 > 100) {
                    ESP_LOGI(TAG, "Time %d 状态 %d, 而且第二个peak超过100ms未回落，重置状态", now, detector->state);
                    detector->state = 0;          
                } else {
                    // 第二个峰值还在持续，可能是有效击打，继续等待回落
                    ESP_LOGI(TAG, "Time %d 状态 %d, 第一个peak超过200ms未回落，但第二个peak未超过100ms，将第二个峰值作为第一个峰值", now, detector->state);
                    detector->state = 1; // 回到第一个峰值状态，继续等待回落
                    detector->peak_accel_1 = detector->peak_accel_2; // 更新第一个峰值为当前峰值
                    detector->trigger_time_1 = detector->trigger_time_2; // 更新第一个峰值时间为当前
                    
                    if (magnitude > detector->peak_accel_1) {
                        detector->peak_accel_1 = magnitude;
                        detector->trigger_time_1 = now;
                    }                    
                }
                return false;
            }
            if (direction1 != 2 - detector->direction) {
                // 方向改变，可能是误触，重置状态
                ESP_LOGI(TAG, "Time %d 状态 %d, 方向改变，可能误触，重置状态", now, detector->state);
                detector->state = 0;
                return false;
            }
            if (magnitude > detector->peak_accel_2) {
                detector->peak_accel_2 = magnitude;
                detector->trigger_time_2 = now;
                return false;
            }

            if (/*magnitude < detector->accel_threshold * 0.6f || */magnitude < detector->peak_accel_2 * 0.6f) {
                // 第二次回落，确认击打结束
                *direction = 2 - detector->direction;
                *velocity = (uint8_t)((detector->peak_accel_1 + detector->peak_accel_2) * 8 + 0.5);

                detector->state = 0; // 重置状态
                ESP_LOGI(TAG, "Time %d 检测到击打！幅值: %.2f g, 力度: %d, 方向: %s",
                         now, detector->peak_accel_2, *velocity, 
                         *direction == DRUM_DIR_DOWN ? "向下" : (*direction == DRUM_DIR_HORIZONTAL ? "水平" : "向上"));
                return true;
            }
        }
    }

    return false;


    // 检查是否在防抖期间
    uint32_t time_since_last = now - detector->last_trigger_time;
    if (time_since_last < detector->debounce_time_ms) {
        // 在防抖期间，记录峰值
        if (magnitude > detector->peak_accel) {
            detector->peak_accel = magnitude;
        }
        return false;
    }

    // 检测击打
    if (magnitude > detector->accel_threshold) {
        detector->last_trigger_time = now;
        detector->peak_accel = magnitude;

        // 计算力度
        *velocity = drum_detector_calculate_velocity(magnitude,
                                                     detector->accel_threshold,
                                                     VELOCITY_MAX_ACCEL);

        // 计算击打方向
        mpu6500_accel_t gravity = {
            .x = detector->gravity_est.gx,
            .y = detector->gravity_est.gy,
            .z = detector->gravity_est.gz
        };
        float angle = drum_detector_calculate_angle(&linear_accel, &gravity);
        *direction = drum_detector_classify_direction(angle);

        const char *dir_str[] = {"向下", "水平", "向上", "未知"};
        ESP_LOGI(TAG, "Time %d 检测到击打！幅值: %.2f g, 力度: %d, 方向: %s (%.1f°)",
                 now, magnitude, *velocity, dir_str[*direction], angle);
        return true;
    }

    return false;
#endif


