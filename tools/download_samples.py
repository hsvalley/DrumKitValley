#!/usr/bin/env python3
"""
免费鼓声样本下载脚本
从公开的免费音频库下载鼓声样本
"""

import os
import sys
import urllib.request
import json

# 免费鼓声样本URL列表（来自公共领域或CC0许可）
# 这些是示例URL，实际使用时需要替换为真实的可用链接

SAMPLE_SOURCES = {
    "rock": {
        "kick": "https://freesound.org/data/previews/XXX/XXX-hq.mp3",  # 需要替换
        "snare": "https://freesound.org/data/previews/XXX/XXX-hq.mp3",
        "openhat": "https://freesound.org/data/previews/XXX/XXX-hq.mp3",
        "hihat": "https://freesound.org/data/previews/XXX/XXX-hq.mp3",
        "tom": "https://freesound.org/data/previews/XXX/XXX-hq.mp3",
        "crash": "https://freesound.org/data/previews/XXX/XXX-hq.mp3",
    },
    # 更多音色组...
}

def download_file(url, output_path):
    """下载文件"""
    try:
        print(f"下载: {url}")
        urllib.request.urlretrieve(url, output_path)
        print(f"保存到: {output_path}")
        return True
    except Exception as e:
        print(f"下载失败: {e}")
        return False

def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    assets_dir = os.path.join(script_dir, "..", "assets", "samples")

    print("=== DrumKit Valley 鼓声样本下载工具 ===")
    print()
    print("注意: 此脚本需要有效的音频URL")
    print("请手动从以下网站下载免费样本:")
    print()
    print("推荐网站:")
    print("1. Freesound.org - https://freesound.org/")
    print("   搜索: 'kick drum', 'snare drum', 'open hi-hat', 'closed hi-hat', 'tom drum', 'crash cymbal'")
    print("   筛选: CC0 或 Public Domain 许可")
    print()
    print("2. 99Sounds - https://99sounds.org/")
    print("   免费鼓音色包")
    print()
    print("3. Bedroom Producers Blog - https://bedroomproducersblog.com/")
    print("   免费样本库")
    print()
    print("下载后请将WAV文件放入:")
    print(f"  {assets_dir}/rock/")
    print(f"  {assets_dir}/jazz/")
    print(f"  {assets_dir}/electronic/")
    print()

    # 如果有有效的URL，可以取消注释以下代码
    # for preset, drums in SAMPLE_SOURCES.items():
    #     preset_dir = os.path.join(assets_dir, preset)
    #     os.makedirs(preset_dir, exist_ok=True)
    #
    #     for drum, url in drums.items():
    #         output_path = os.path.join(preset_dir, f"{drum}.wav")
    #         download_file(url, output_path)

if __name__ == "__main__":
    main()
