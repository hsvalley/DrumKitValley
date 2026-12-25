#include "audio_mixer.h"
#include <string.h>
#include "esp_log.h"

static const char *TAG = "AUDIO_MIXER";

void audio_mixer_init(audio_mixer_t *mixer)
{
    memset(mixer, 0, sizeof(audio_mixer_t));
    mixer->master_volume = 80;
    ESP_LOGI(TAG, "Audio mixer initialized");
}

void audio_mixer_trigger_sound(audio_mixer_t *mixer, const int16_t *audio_data,
                               uint32_t sample_count, uint8_t velocity)
{
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!mixer->voices[i].active) {
            mixer->voices[i].audio_data = audio_data;
            mixer->voices[i].total_samples = sample_count;
            mixer->voices[i].current_position = 0;
            mixer->voices[i].volume = velocity;
            mixer->voices[i].active = true;

            ESP_LOGD(TAG, "Trigger sound voice=%d, samples=%lu, velocity=%d",
                     i, sample_count, velocity);
            return;
        }
    }

    ESP_LOGW(TAG, "All voices are in use, cannot trigger new sound");
}

void audio_mixer_process(audio_mixer_t *mixer, int16_t *output, size_t samples)
{
    memset(output, 0, samples * sizeof(int16_t));

    for (int v = 0; v < MAX_VOICES; v++) {
        voice_t *voice = &mixer->voices[v];
        if (!voice->active) {
            continue;
        }

        for (size_t i = 0; i < samples; i++) {
            if (voice->current_position >= voice->total_samples) {
                voice->active = false;
                break;
            }

            int32_t sample = voice->audio_data[voice->current_position];
            sample = (sample * voice->volume * mixer->master_volume) / (127 * 100);

            int32_t mixed = output[i] + sample;
            if (mixed > 32767) {
                mixed = 32767;
            }
            if (mixed < -32768) {
                mixed = -32768;
            }

            output[i] = (int16_t)mixed;
            voice->current_position++;
        }
    }
}

void audio_mixer_set_volume(audio_mixer_t *mixer, uint8_t volume)
{
    if (volume > 100) {
        volume = 100;
    }
    mixer->master_volume = volume;
    ESP_LOGI(TAG, "Master volume set to %d%%", volume);
}

uint8_t audio_mixer_get_volume(const audio_mixer_t *mixer)
{
    return mixer->master_volume;
}

int audio_mixer_get_active_voices(const audio_mixer_t *mixer)
{
    int count = 0;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (mixer->voices[i].active) {
            count++;
        }
    }
    return count;
}
