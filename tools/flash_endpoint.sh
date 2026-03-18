#!/bin/bash
# 端点设备烧录脚本

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$SCRIPT_DIR/../firmware/endpoint"

echo "=== DrumKit Endpoint 烧录脚本 ==="
echo "项目目录: $PROJECT_DIR"

# 检查ESP-IDF环境
if [ -z "$IDF_PATH" ]; then
    echo "错误: ESP-IDF环境未设置"
    echo "请先运行: . $HOME/esp/esp-idf/export.sh"
    exit 1
fi

cd "$PROJECT_DIR"

# 构建项目
echo ""
echo "正在构建项目..."
idf.py build

if [ $? -ne 0 ]; then
    echo "构建失败！"
    exit 1
fi

# 烧录
echo ""
echo "正在烧录到设备..."
idf.py -p ${1:-/dev/ttyUSB0} flash

if [ $? -ne 0 ]; then
    echo "烧录失败！"
    exit 1
fi

# 监控串口
echo ""
echo "烧录成功！启动串口监控..."
idf.py -p ${1:-/dev/ttyUSB0} monitor
