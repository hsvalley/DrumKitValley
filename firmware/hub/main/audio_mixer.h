#ifndef AUDIO_MIXER_H
#define AUDIO_MIXER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define MAX_VOICES 8              // 最大同时发声数
#define SAMPLE_RATE 44100         // 采样率
#define BUFFER_SIZE 512           // DMA缓冲区大小

// Voice结构（单个发声通道）
typedef struct {
    const int16_t *audio_data;    // 音频数据指针
    uint32_t total_samples;       // 总采样数
    uint32_t current_position;    // 当前播放位置
    uint8_t volume;               // 音量（0-127）
    bool active;                  // 是否激活
} voice_t;

// 音频混音器结构
typedef struct {
    voice_t voices[MAX_VOICES];
    uint8_t master_volume;        // 主音量（0-100）
    int16_t mix_buffer[BUFFER_SIZE];
} audio_mixer_t;

/**
 * @brief 初始化音频混音器
 */
void audio_mixer_init(audio_mixer_t *mixer);

/**
 * @brief 触发声音播放
 *
 * @param mixer 混音器实例
 * @param audio_data 音频数据指针
 * @param sample_count 采样数
 * @param velocity 力度（0-127）
 */
void audio_mixer_trigger_sound(audio_mixer_t *mixer, const int16_t *audio_data,
                               uint32_t sample_count, uint8_t velocity);

/**
 * @brief 处理混音
 *
 * @param mixer 混音器实例
 * @param output 输出缓冲区
 * @param samples 采样数
 */
void audio_mixer_process(audio_mixer_t *mixer, int16_t *output, size_t samples);

/**
 * @brief 设置主音量
 *
 * @param mixer 混音器实例
 * @param volume 音量（0-100）
 */
void audio_mixer_set_volume(audio_mixer_t *mixer, uint8_t volume);

/**
 * @brief 获取主音量
 */
uint8_t audio_mixer_get_volume(const audio_mixer_t *mixer);

/**
 * @brief 获取活跃voice数量
 */
int audio_mixer_get_active_voices(const audio_mixer_t *mixer);

#endif // AUDIO_MIXER_H
