# DrumKitValley - 无线电子架子鼓系统

一个基于ESP32的无线电子架子鼓系统，包含端点设备固件、中心设备固件和跨平台手机APP。

## 📋 项目概述

### 系统架构

- **端点设备**：ESP32-C3 + MPU6500加速度传感器，检测击鼓动作
- **中心设备**：ESP32-S3 + MAX98357 DAC，音频混音和输出
- **手机APP**：Flutter开发，支持Android和iOS

### 通信方式

- 端点设备 → 中心设备：ESP-NOW（低延迟）
- 手机APP ↔ 中心设备：WiFi AP + TCP

## 🚀 快速开始

### 1. 固件开发

#### 环境要求
- ESP-IDF v5.0+
- Python 3.7+

#### 编译端点设备固件
```bash
cd firmware/endpoint
idf.py set-target esp32c3
idf.py build
idf.py -p COM3 flash monitor
```

#### 编译中心设备固件
```bash
cd firmware/hub
idf.py set-target esp32s3
idf.py build
idf.py -p COM4 flash monitor
```

### 2. 手机APP开发

#### 环境要求
- Flutter 3.0+
- Dart SDK

#### 运行APP
```bash
cd app
flutter pub get
flutter run
```

### 3. 音频资源准备

#### 准备WAV文件
- 格式：PCM
- 采样率：44100 Hz
- 位深：16-bit
- 声道：单声道或立体声

#### 转换音频文件
```bash
cd tools
python audio_converter.py kick.wav kick_drum.h kick_drum
python audio_converter.py snare.wav snare_drum.h snare_drum
python audio_converter.py openhat.wav openhat_drum.h openhat_drum
python audio_converter.py hihat.wav hihat_drum.h hihat_drum
python audio_converter.py tom.wav tom_drum.h tom_drum
python audio_converter.py crash.wav crash_drum.h crash_drum
```

#### 更新sound_bank.c
将生成的.h文件包含到`firmware/hub/main/sound_bank.c`中，替换占位数据。

## 📁 项目结构

```
DrumKitValley/
├── firmware/              # ESP32固件
│   ├── endpoint/          # 端点设备固件（ESP32-C3）
│   │   ├── main/
│   │   │   ├── main.c              # 主程序
│   │   │   ├── mpu6500_driver.c    # MPU6500驱动
│   │   │   ├── drum_detector.c     # 击鼓检测算法
│   │   │   ├── espnow_sender.c     # ESP-NOW发送
│   │   │   └── config.h            # 配置文件
│   │   ├── CMakeLists.txt
│   │   └── sdkconfig.defaults
│   └── hub/               # 中心设备固件（ESP32-S3）
│       ├── main/
│       │   ├── main.c              # 主程序
│       │   ├── wifi_ap.c           # WiFi AP
│       │   ├── espnow_receiver.c   # ESP-NOW接收
│       │   ├── audio_mixer.c       # 音频混音器
│       │   ├── i2s_output.c        # I2S输出
│       │   ├── tcp_server.c        # TCP服务器
│       │   ├── protocol_handler.c  # 协议处理
│       │   ├── config_manager.c    # 配置管理
│       │   ├── sound_bank.c        # 音频资源库
│       │   └── config.h            # 配置文件
│       ├── CMakeLists.txt
│       └── sdkconfig.defaults
├── app/                   # Flutter手机APP
│   ├── lib/
│   │   ├── main.dart              # 应用入口
│   │   ├── models/                # 数据模型
│   │   ├── services/              # 服务层
│   │   ├── screens/               # 界面
│   │   └── widgets/               # 组件
│   └── pubspec.yaml
├── tools/                 # 开发工具
│   ├── audio_converter.py         # 音频转换工具
│   ├── flash_endpoint.sh          # 端点设备烧录脚本
│   └── flash_hub.sh               # 中心设备烧录脚本
└── docs/                  # 文档
    ├── architecture.md            # 架构设计
    ├── protocol.md                # 通信协议
    └── hardware.md                # 硬件说明
```

## ✨ 功能特性

- ✅ 低延迟击鼓响应（<20ms）
- ✅ 支持最多8个端点设备同时工作
- ✅ 高质量音频输出（44.1kHz 16-bit）
- ✅ 3种音色组（Rock、Jazz、Electronic）
- ✅ 可调节灵敏度和音量
- ✅ 手机APP远程配置
- ✅ 设备配对和管理
- ✅ 配置持久化存储

## 🔧 配置说明

### 端点设备配置

编辑`firmware/endpoint/main/config.h`：

```c
#define DEVICE_ID 1              // 设备ID（1-8）
#define DRUM_TYPE 0              // 鼓类型（0=Kick,1=Snare,2=OpenHat,3=HiHat,4=Tom,5=Crash）
#define ACCEL_THRESHOLD 2.0f     // 加速度阈值（g）
#define SAMPLE_RATE_HZ 1000      // 采样率
```

### 中心设备配置

编辑`firmware/hub/main/config.h`：

```c
#define WIFI_SSID "DrumKitValley"    // WiFi名称
#define WIFI_PASSWORD "12345678"      // WiFi密码
#define TCP_SERVER_PORT 8080          // TCP端口
```

### APP连接配置

1. 连接到WiFi：`DrumKitValley`
2. 密码：`12345678`
3. 服务器地址：`192.168.4.1:8080`

## 📊 性能指标

- 端到端延迟：<20ms
- ESP-NOW丢包率：<1%
- 最大同时发声数：8
- 音频采样率：44.1kHz
- 音频位深：16-bit
- 最大设备数：8

## 🛠️ 开发工具

### 烧录脚本

```bash
# 烧录端点设备
./tools/flash_endpoint.sh /dev/ttyUSB0

# 烧录中心设备
./tools/flash_hub.sh /dev/ttyUSB1
```

### 音频转换

```bash
python tools/audio_converter.py input.wav output.h array_name
```

## 📝 协议说明

详细的通信协议请参考 [docs/protocol.md](docs/protocol.md)

### ESP-NOW协议（端点→中心）

固定16字节数据包，包含设备ID、鼓类型、击打力度等信息。

### TCP协议（APP↔中心）

基于JSON的请求-响应模式，支持以下命令：
- `get_devices` - 获取设备列表
- `pair_device` - 配对新设备
- `set_sound_preset` - 设置音色组
- `set_sensitivity` - 设置灵敏度
- `set_volume` - 设置音量
- `get_config` - 获取配置
- `remove_device` - 移除设备

## 🐛 故障排除

### 端点设备无法连接

1. 检查中心设备是否已启动
2. 确认ESP-NOW使用相同的WiFi信道
3. 检查设备MAC地址配置

### 音频无输出

1. 检查I2S引脚配置
2. 确认MAX98357连接正确
3. 检查音量设置

### APP无法连接

1. 确认已连接到DrumKitValley WiFi
2. 检查服务器地址（192.168.4.1:8080）
3. 查看中心设备日志

## 📄 许可证

MIT License

## 🤝 贡献

欢迎提交Issue和Pull Request！

## 📧 联系方式

如有问题，请提交Issue或联系开发者。
