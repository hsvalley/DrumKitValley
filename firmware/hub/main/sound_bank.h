#ifndef SOUND_BANK_H
#define SOUND_BANK_H

#include <stdint.h>

// 音色预设
typedef struct {
    const char *name;
    const int16_t *kick_data;
    uint32_t kick_length;
    const int16_t *snare_data;
    uint32_t snare_length;
    const int16_t *openhat_data;
    uint32_t openhat_length;
    const int16_t *hihat_data;
    uint32_t hihat_length;
    const int16_t *tom_data;
    uint32_t tom_length;
    const int16_t *crash_data;
    uint32_t crash_length;
} sound_preset_t;

// 鼓类型枚举
typedef enum {
    DRUM_TYPE_KICK = 0,
    DRUM_TYPE_SNARE = 1,
    DRUM_TYPE_OPENHAT = 2,
    DRUM_TYPE_HIHAT = 3,
    DRUM_TYPE_TOM = 4,
    DRUM_TYPE_CRASH = 5
} drum_type_t;

/**
 * @brief 获取音色预设
 *
 * @param preset_id 预设ID（0-2）
 * @return const sound_preset_t*
 */
const sound_preset_t* sound_bank_get_preset(uint8_t preset_id);

/**
 * @brief 获取指定音色和鼓类型的音频数据
 *
 * @param preset_id 预设ID
 * @param drum_type 鼓类型
 * @param length 输出音频长度
 * @return const int16_t* 音频数据指针
 */
const int16_t* sound_bank_get_audio(uint8_t preset_id, uint8_t drum_type, uint32_t *length);

/**
 * @brief 获取音色预设数量
 */
uint8_t sound_bank_get_preset_count(void);

#endif // SOUND_BANK_H
