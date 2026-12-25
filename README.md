# DrumKitValley - 无线电子架子鼓系统

一个基于ESP32的无线电子架子鼓系统，包含端点设备固件、中心设备固件和跨平台手机APP。
主要应用于吉他手在街头弹唱但没有架子鼓手时，可以在脚上，手上绑上端点设备，实现一人既演奏吉他又打架子鼓。

## 系统架构

- **端点设备**：ESP32-C3 + MPU6500加速度传感器，检测击鼓动作
- **中心设备**：ESP32-S3 + MAX98357 DAC，音频混音和输出
- **手机APP**：Flutter开发，支持Android和iOS

## 通信方式

- 端点设备 → 中心设备：ESP-NOW
- 手机APP ↔ 中心设备：WiFi AP + TCP

## 项目结构

```
DrumKitValley/
├── firmware/          # ESP32固件
│   ├── endpoint/      # 端点设备固件（ESP32-C3）
│   └── hub/           # 中心设备固件（ESP32-S3）
├── app/               # Flutter手机APP
├── tools/             # 开发工具
├── assets/            # 资源文件
└── docs/              # 文档
```

## 功能特性

- 低延迟击鼓响应（<20ms）
- 支持最多8个端点设备同时工作
- 高质量音频输出（44.1kHz 16-bit）
- 3种音色组（Rock、Jazz、Electronic）
- 可调节灵敏度和音量
- 手机APP远程配置

## 开发环境要求

- ESP-IDF v5.0+
- Flutter 3.0+
- Python 3.7+（用于音频转换工具）

## 快速开始

详细的开发和使用说明请参考 `docs/` 目录下的文档。

## 许可证

MIT License
