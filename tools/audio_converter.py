#!/usr/bin/env python3
"""
WAV音频文件转C数组工具
将WAV文件转换为C语言int16_t数组，用于嵌入式系统
"""

import wave
import sys
import os

def wav_to_c_array(wav_file, output_file, array_name):
    """
    将WAV文件转换为C数组

    Args:
        wav_file: 输入WAV文件路径
        output_file: 输出.h文件路径
        array_name: 数组名称
    """
    try:
        with wave.open(wav_file, 'rb') as wav:
            # 检查WAV格式
            channels = wav.getnchannels()
            sample_width = wav.getsampwidth()
            framerate = wav.getframerate()
            n_frames = wav.getnframes()

            print(f"WAV文件信息:")
            print(f"  声道数: {channels}")
            print(f"  采样位深: {sample_width * 8} bit")
            print(f"  采样率: {framerate} Hz")
            print(f"  总帧数: {n_frames}")

            # 验证格式
            # 位深必须是 16-bit：本脚本按“每 2 字节一个样本”解析，
            # 24-bit 等其它位深会被错位读取、产出垃圾数据，所以直接报错退出。
            if sample_width != 2:
                print(f"错误: 采样位深为 {sample_width * 8} bit，本工具只接受 16-bit PCM。")
                print(f"      请先用 ffmpeg 归一化，例如:")
                print(f"        ffmpeg -y -i \"{wav_file}\" -ac 1 -ar 48000 -sample_fmt s16 norm.wav")
                print(f"      或直接运行 tools/convert_all_samples.ps1 / .sh（两者都已包含该步骤）。")
                sys.exit(1)
            if framerate != 48000:
                print(f"警告: 采样率是 {framerate} Hz，而 I2S 以 48000 Hz 播放，会变调。")
                print(f"      建议先重采样到 48000 Hz。")

            # 读取音频数据
            frames = wav.readframes(n_frames)
            samples = []

            # 转换为int16采样值
            for i in range(0, len(frames), 2):
                if i + 1 < len(frames):
                    sample = int.from_bytes(frames[i:i+2], byteorder='little', signed=True)
                    samples.append(sample)

            # 如果是立体声，转换为单声道（取平均）
            if channels == 2:
                mono_samples = []
                for i in range(0, len(samples), 2):
                    if i + 1 < len(samples):
                        mono_samples.append((samples[i] + samples[i+1]) // 2)
                samples = mono_samples
                print(f"已转换为单声道，采样数: {len(samples)}")

        # 写入C头文件
        # 显式指定 UTF-8：否则在中文 Windows 上会按 GBK 落盘，换工具链/CI 易报编码错
        with open(output_file, 'w', encoding='utf-8') as f:
            f.write(f'#ifndef {array_name.upper()}_H\n')
            f.write(f'#define {array_name.upper()}_H\n\n')
            f.write(f'#include <stdint.h>\n\n')
            f.write(f'// 音频数据长度\n')
            f.write(f'const uint32_t {array_name}_length = {len(samples)};\n\n')
            f.write(f'// 音频数据数组（16-bit PCM）\n')
            f.write(f'const int16_t {array_name}_data[] = {{\n')

            # 每行16个采样值
            for i in range(0, len(samples), 16):
                line_samples = samples[i:i+16]
                line = '    ' + ', '.join(f'{s:6d}' for s in line_samples)
                f.write(line + ',\n')

            f.write('};\n\n')
            f.write(f'#endif // {array_name.upper()}_H\n')

        print(f"\n转换完成！")
        print(f"输出文件: {output_file}")
        print(f"数组名称: {array_name}_data")
        print(f"数组长度: {array_name}_length = {len(samples)}")
        print(f"文件大小: {os.path.getsize(output_file)} 字节")

    except Exception as e:
        print(f"错误: {e}")
        sys.exit(1)

def main():
    if len(sys.argv) != 4:
        print("用法: python audio_converter.py <input.wav> <output.h> <array_name>")
        print("\n示例:")
        print("  python audio_converter.py kick.wav kick_drum.h kick_drum")
        print("\n要求:")
        print("  - WAV格式: PCM")
        print("  - 采样率: 48000 Hz（推荐）")
        print("  - 位深: 16-bit")
        print("  - 声道: 单声道或立体声（自动转换为单声道）")
        sys.exit(1)

    wav_file = sys.argv[1]
    output_file = sys.argv[2]
    array_name = sys.argv[3]

    if not os.path.exists(wav_file):
        print(f"错误: 文件不存在: {wav_file}")
        sys.exit(1)

    wav_to_c_array(wav_file, output_file, array_name)

if __name__ == '__main__':
    main()
