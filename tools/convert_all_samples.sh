#!/bin/bash
# 批量转换所有音频样本
#
# 流程与 tools/convert_all_samples.ps1 保持一致：
#   原始素材 --ffmpeg--> 16bit / 48kHz / 单声道 --audio_converter.py--> C 头文件
#
# 注意：原始素材通常是 24bit / 44.1kHz。audio_converter.py 只接受 16-bit PCM，
# 直接喂原始文件会按“每 2 字节一个样本”错位解析，产出垃圾数据。
# 所以归一化这一步不能省。

set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ASSETS_DIR="$SCRIPT_DIR/../assets"
GENERATED_DIR="$ASSETS_DIR/generated"
NORMALIZED_DIR="$GENERATED_DIR/_normalized_wav"

DRUMS=(kick snare openhat hihat tom crash)
PRESETS=(rock jazz electronic)

echo "=== DrumKit Valley 音频样本转换工具 ==="
echo ""

# 依赖检查
if ! command -v python3 &> /dev/null; then
    echo "错误: 未找到 python3" >&2
    echo "请先安装 Python 3.7+" >&2
    exit 1
fi

if ! command -v ffmpeg &> /dev/null; then
    echo "错误: 未找到 ffmpeg" >&2
    echo "归一化到 16bit/48kHz/单声道 需要 ffmpeg，请先安装并加入 PATH" >&2
    exit 1
fi

# 创建输出目录
for preset in "${PRESETS[@]}"; do
    mkdir -p "$GENERATED_DIR/$preset"
    mkdir -p "$NORMALIZED_DIR/$preset"
done

# 转换函数
convert_preset() {
    local preset=$1
    echo "转换 $preset 音色组..."

    local converted=0
    local skipped=0

    for drum in "${DRUMS[@]}"; do
        local input="$ASSETS_DIR/samples/$preset/$drum.wav"
        local normalized="$NORMALIZED_DIR/$preset/$drum.wav"
        local output="$GENERATED_DIR/$preset/${drum}_drum.h"
        local array_name="${preset}_${drum}"

        if [ ! -f "$input" ]; then
            echo "  警告: $input 不存在，跳过"
            skipped=$((skipped + 1))
            continue
        fi

        echo "  归一化 $drum.wav -> 16bit 单声道 48kHz..."
        if ! ffmpeg -y -hide_banner -loglevel error -i "$input" \
                    -ac 1 -ar 48000 -sample_fmt s16 "$normalized"; then
            echo "错误: 归一化失败: $input" >&2
            exit 1
        fi

        echo "  转换 $drum.wav -> C 头文件..."
        if python3 "$SCRIPT_DIR/audio_converter.py" "$normalized" "$output" "$array_name"; then
            converted=$((converted + 1))
        else
            echo "错误: 转换失败: $input" >&2
            exit 1
        fi
    done

    echo "  完成: $converted 个文件已转换, $skipped 个文件跳过"
    echo ""
}

# 转换所有音色组
for preset in "${PRESETS[@]}"; do
    convert_preset "$preset"
done

echo "=========================================="
echo "转换完成！"
echo ""
echo "生成的头文件位于: $GENERATED_DIR"
echo ""
echo "下一步:"
echo "1. 检查生成的头文件"
echo "2. 更新 firmware/hub/main/sound_bank.c"
echo "3. 重新编译固件"
echo ""
echo "详细说明请参考: assets/README.md"
