#!/bin/bash
# 批量转换所有音频样本

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ASSETS_DIR="$SCRIPT_DIR/../assets"

echo "=== DrumKit Valley 音频样本转换工具 ==="
echo ""

# 创建输出目录
mkdir -p "$ASSETS_DIR/generated/rock"
mkdir -p "$ASSETS_DIR/generated/jazz"
mkdir -p "$ASSETS_DIR/generated/electronic"

# 转换函数
convert_preset() {
    local preset=$1
    echo "转换 $preset 音色组..."

    local converted=0
    local skipped=0

    for drum in kick snare openhat hihat tom crash; do
        input="$ASSETS_DIR/samples/$preset/$drum.wav"
        output="$ASSETS_DIR/generated/$preset/${drum}_drum.h"
        array_name="${preset}_${drum}"

        if [ -f "$input" ]; then
            echo "  转换 $drum.wav..."
            python3 "$SCRIPT_DIR/audio_converter.py" "$input" "$output" "$array_name"
            if [ $? -eq 0 ]; then
                ((converted++))
            fi
        else
            echo "  ⚠️  警告: $input 不存在，跳过"
            ((skipped++))
        fi
    done

    echo "  完成: $converted 个文件已转换, $skipped 个文件跳过"
    echo ""
}

# 检查Python是否可用
if ! command -v python3 &> /dev/null; then
    echo "错误: 未找到 python3"
    echo "请先安装 Python 3.7+"
    exit 1
fi

# 转换所有音色组
convert_preset "rock"
convert_preset "jazz"
convert_preset "electronic"

echo "=========================================="
echo "✅ 转换完成！"
echo ""
echo "生成的头文件位于: $ASSETS_DIR/generated/"
echo ""
echo "下一步:"
echo "1. 检查生成的头文件"
echo "2. 更新 firmware/hub/main/sound_bank.c"
echo "3. 重新编译固件"
echo ""
echo "详细说明请参考: assets/README.md"
