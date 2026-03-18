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
    detector->peak_accel = 0.0f;

    // 初始化重力估计器
    detector->gravity_est.gx = 0.0f;
    detector->gravity_est.gy = 0.0f;
    detector->gravity_est.gz = 1.0f;  // 假设初始Z轴向上
    detector->gravity_est.alpha = 0.96f;  // 低通滤波系数
}

void drum_detector_remove_gravity(drum_detector_t *detector,
                                  const mpu6500_accel_t *accel,
                                  mpu6500_accel_t *linear_accel)
{
    gravity_estimator_t *ge = &detector->gravity_est;

    // 低通滤波估计重力矢量
    ge->gx = ge->alpha * ge->gx + (1.0f - ge->alpha) * accel->x;
    ge->gy = ge->alpha * ge->gy + (1.0f - ge->alpha) * accel->y;
    ge->gz = ge->alpha * ge->gz + (1.0f - ge->alpha) * accel->z;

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

uint8_t drum_detector_calculate_velocity(float magnitude, float threshold, float max_accel)
{
    if (magnitude <= threshold) {
        return 0;
    }

    // 线性映射到0-127
    float normalized = (magnitude - threshold) / (max_accel - threshold);

    // 限制范围
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;

    return (uint8_t)(normalized * 127.0f);
}

bool drum_detector_detect_with_direction(drum_detector_t *detector,
                                         const mpu6500_accel_t *accel,
                                         uint8_t *velocity,
                                         drum_direction_t *direction)
{
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000); // 转换为毫秒

    // 去除重力分量
    mpu6500_accel_t linear_accel;
    drum_detector_remove_gravity(detector, accel, &linear_accel);

    // 计算线性加速度幅值
    float magnitude = drum_detector_magnitude(&linear_accel);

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
        ESP_LOGI(TAG, "检测到击打！幅值: %.2f g, 力度: %d, 方向: %s (%.1f°)",
                 magnitude, *velocity, dir_str[*direction], angle);
        return true;
    }

    return false;
}

bool drum_detector_detect(drum_detector_t *detector, const mpu6500_accel_t *accel, uint8_t *velocity)
{
    drum_direction_t direction;
    return drum_detector_detect_with_direction(detector, accel, velocity, &direction);
}
