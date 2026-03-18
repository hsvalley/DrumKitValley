#include "sound_bank.h"
#include <stddef.h>

// 临时占位音频数据（实际使用时需要替换为真实音频）
// 这里使用简单的正弦波作为示例
static const int16_t dummy_kick[] = {0, 8192, 16384, 8192, 0, -8192, -16384, -8192};
static const int16_t dummy_snare[] = {0, 12288, 24576, 12288, 0, -12288, -24576, -12288};
static const int16_t dummy_hihat[] = {0, 4096, 8192, 4096, 0, -4096, -8192, -4096};
static const int16_t dummy_crash[] = {0, 16384, 32767, 16384, 0, -16384, -32767, -16384};

// 音色预设数组
static const sound_preset_t presets[] = {
    // Rock预设
    {
        .name = "Rock",
        .kick_data = dummy_kick,
        .kick_length = sizeof(dummy_kick) / sizeof(int16_t),
        .snare_data = dummy_snare,
        .snare_length = sizeof(dummy_snare) / sizeof(int16_t),
        .hihat_data = dummy_hihat,
        .hihat_length = sizeof(dummy_hihat) / sizeof(int16_t),
        .crash_data = dummy_crash,
        .crash_length = sizeof(dummy_crash) / sizeof(int16_t),
    },
    // Jazz预设
    {
        .name = "Jazz",
        .kick_data = dummy_kick,
        .kick_length = sizeof(dummy_kick) / sizeof(int16_t),
        .snare_data = dummy_snare,
        .snare_length = sizeof(dummy_snare) / sizeof(int16_t),
        .hihat_data = dummy_hihat,
        .hihat_length = sizeof(dummy_hihat) / sizeof(int16_t),
        .crash_data = dummy_crash,
        .crash_length = sizeof(dummy_crash) / sizeof(int16_t),
    },
    // Electronic预设
    {
        .name = "Electronic",
        .kick_data = dummy_kick,
        .kick_length = sizeof(dummy_kick) / sizeof(int16_t),
        .snare_data = dummy_snare,
        .snare_length = sizeof(dummy_snare) / sizeof(int16_t),
        .hihat_data = dummy_hihat,
        .hihat_length = sizeof(dummy_hihat) / sizeof(int16_t),
        .crash_data = dummy_crash,
        .crash_length = sizeof(dummy_crash) / sizeof(int16_t),
    }
};

const sound_preset_t* sound_bank_get_preset(uint8_t preset_id)
{
    if (preset_id >= sizeof(presets) / sizeof(presets[0])) {
        return &presets[0]; // 默认返回第一个
    }
    return &presets[preset_id];
}

const int16_t* sound_bank_get_audio(uint8_t preset_id, uint8_t drum_type, uint32_t *length)
{
    const sound_preset_t *preset = sound_bank_get_preset(preset_id);

    switch (drum_type) {
        case DRUM_TYPE_KICK:
            *length = preset->kick_length;
            return preset->kick_data;
        case DRUM_TYPE_SNARE:
            *length = preset->snare_length;
            return preset->snare_data;
        case DRUM_TYPE_HIHAT:
            *length = preset->hihat_length;
            return preset->hihat_data;
        case DRUM_TYPE_CRASH:
            *length = preset->crash_length;
            return preset->crash_data;
        default:
            *length = preset->kick_length;
            return preset->kick_data;
    }
}

uint8_t sound_bank_get_preset_count(void)
{
    return sizeof(presets) / sizeof(presets[0]);
}
