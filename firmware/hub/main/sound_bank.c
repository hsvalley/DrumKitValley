#include "sound_bank.h"
#include <stddef.h>

#include "../../../assets/generated/rock/kick_drum.h"
#include "../../../assets/generated/rock/snare_drum.h"
#include "../../../assets/generated/rock/openhat_drum.h"
#include "../../../assets/generated/rock/hihat_drum.h"
#include "../../../assets/generated/rock/tom_drum.h"
#include "../../../assets/generated/rock/crash_drum.h"
#include "../../../assets/generated/jazz/kick_drum.h"
#include "../../../assets/generated/jazz/snare_drum.h"
#include "../../../assets/generated/jazz/openhat_drum.h"
#include "../../../assets/generated/jazz/hihat_drum.h"
#include "../../../assets/generated/jazz/tom_drum.h"
#include "../../../assets/generated/jazz/crash_drum.h"
#include "../../../assets/generated/electronic/kick_drum.h"
#include "../../../assets/generated/electronic/snare_drum.h"
#include "../../../assets/generated/electronic/openhat_drum.h"
#include "../../../assets/generated/electronic/hihat_drum.h"
#include "../../../assets/generated/electronic/tom_drum.h"
#include "../../../assets/generated/electronic/crash_drum.h"
    
// 音色预设数组
static const sound_preset_t presets[] = {
    // Rock预设
    {
        .name = "Rock",
        .kick_data = rock_kick_data,
        .kick_length = sizeof(rock_kick_data) / sizeof(int16_t),
        .snare_data = rock_snare_data,
        .snare_length = sizeof(rock_snare_data) / sizeof(int16_t),
        .openhat_data = rock_openhat_data,
        .openhat_length = sizeof(rock_openhat_data) / sizeof(int16_t),
        .hihat_data = rock_hihat_data,
        .hihat_length = sizeof(rock_hihat_data) / sizeof(int16_t),
        .tom_data = rock_tom_data,
        .tom_length = sizeof(rock_tom_data) / sizeof(int16_t),
        .crash_data = rock_crash_data,
        .crash_length = sizeof(rock_crash_data) / sizeof(int16_t),
    },
    // Jazz预设
    {
        .name = "Jazz",
        .kick_data = jazz_kick_data,
        .kick_length = sizeof(jazz_kick_data) / sizeof(int16_t),
        .snare_data = jazz_snare_data,
        .snare_length = sizeof(jazz_snare_data) / sizeof(int16_t),
        .openhat_data = jazz_openhat_data,
        .openhat_length = sizeof(jazz_openhat_data) / sizeof(int16_t),
        .hihat_data = jazz_hihat_data,
        .hihat_length = sizeof(jazz_hihat_data) / sizeof(int16_t),
        .tom_data = jazz_tom_data,
        .tom_length = sizeof(jazz_tom_data) / sizeof(int16_t),
        .crash_data = jazz_crash_data,
        .crash_length = sizeof(jazz_crash_data) / sizeof(int16_t),
    },
    // Electronic预设
    {
        .name = "Electronic",
        .kick_data = electronic_kick_data,
        .kick_length = sizeof(electronic_kick_data) / sizeof(int16_t),
        .snare_data = electronic_snare_data,
        .snare_length = sizeof(electronic_snare_data) / sizeof(int16_t),
        .openhat_data = electronic_openhat_data,
        .openhat_length = sizeof(electronic_openhat_data) / sizeof(int16_t),
        .hihat_data = electronic_hihat_data,
        .hihat_length = sizeof(electronic_hihat_data) / sizeof(int16_t),
        .tom_data = electronic_tom_data,
        .tom_length = sizeof(electronic_tom_data) / sizeof(int16_t),
        .crash_data = electronic_crash_data,
        .crash_length = sizeof(electronic_crash_data) / sizeof(int16_t),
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
        case DRUM_TYPE_OPENHAT:
            *length = preset->openhat_length;
            return preset->openhat_data;
        case DRUM_TYPE_HIHAT:
            *length = preset->hihat_length;
            return preset->hihat_data;
        case DRUM_TYPE_TOM:
            *length = preset->tom_length;
            return preset->tom_data;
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
