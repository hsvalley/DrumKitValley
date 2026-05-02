# DrumKit Valley 开发指南

## 开发环境搭建

### 1. ESP32固件开发环境

#### 安装ESP-IDF

**Linux/macOS:**
```bash
mkdir -p ~/esp
cd ~/esp
git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32,esp32s3,esp32c3
. ./export.sh
```

**Windows:**
下载并安装 [ESP-IDF Windows Installer](https://dl.espressif.com/dl/esp-idf/)

#### 验证安装
```bash
idf.py --version
```

### 2. Flutter开发环境

#### 安装Flutter

**Linux/macOS:**
```bash
git clone https://github.com/flutter/flutter.git -b stable
export PATH="$PATH:`pwd`/flutter/bin"
flutter doctor
```

**Windows:**
下载并安装 [Flutter SDK](https://flutter.dev/docs/get-started/install/windows)

#### 验证安装
```bash
flutter doctor
```

### 3. Python环境

```bash
python3 --version  # 需要3.7+
pip3 install wave
```

## 编译和烧录

### 端点设备固件

```bash
cd firmware/endpoint

# 配置设备参数
# 编辑 main/config.h，设置 DEVICE_ID 和 DRUM_TYPE

# 编译
idf.py set-target esp32c3
idf.py build

# 烧录
idf.py -p /dev/ttyUSB0 flash monitor
```

### 中心设备固件

```bash
cd firmware/hub

# 编译
idf.py set-target esp32s3
idf.py build

# 烧录
idf.py -p /dev/ttyUSB1 flash monitor
```

### Flutter APP

```bash
cd app

# 获取依赖
flutter pub get

# 运行（Android）
flutter run

# 构建APK
flutter build apk --release

# 构建iOS（需要macOS）
flutter build ios --release
```

## 音频资源制作

### 1. 准备音频文件

- 使用Audacity等工具录制或编辑鼓声
- 导出为WAV格式：
  - 采样率：44100 Hz
  - 位深：16-bit
  - 声道：单声道（推荐）或立体声

### 2. 转换为C数组

```bash
cd tools

# 转换各种鼓声
python audio_converter.py kick.wav kick_drum.h kick_drum
python audio_converter.py snare.wav snare_drum.h snare_drum
python audio_converter.py openhat.wav openhat_drum.h openhat_drum
python audio_converter.py hihat.wav hihat_drum.h hihat_drum
python audio_converter.py tom.wav tom_drum.h tom_drum
python audio_converter.py crash.wav crash_drum.h crash_drum
```

### 3. 更新固件

编辑 `firmware/hub/main/sound_bank.c`，包含生成的头文件并更新音色预设数组。

## 调试技巧

### 查看ESP32日志

```bash
idf.py -p /dev/ttyUSB0 monitor
```

### 设置日志级别

在代码中：
```c
esp_log_level_set("TAG", ESP_LOG_DEBUG);
```

### Flutter调试

```bash
flutter run --verbose
flutter logs
```

### 网络调试

使用TCP客户端测试协议：
```bash
nc 192.168.4.1 8080
{"cmd":"get_config","seq":1}
```

## 常见问题

### Q: 编译时提示找不到头文件
A: 检查CMakeLists.txt中的INCLUDE_DIRS配置

### Q: ESP-NOW无法通信
A: 确保两个设备使用相同的WiFi信道

### Q: 音频有杂音
A: 检查I2S引脚配置和DMA缓冲区大小

### Q: APP无法连接
A: 确认已连接到DrumKitValley WiFi，IP地址为192.168.4.1

## 性能优化

### 降低延迟
- 减小音频缓冲区大小
- 提高ESP-NOW任务优先级
- 使用DMA传输

### 降低功耗
- 降低端点设备采样率
- 使用深度睡眠模式
- 优化WiFi功率设置

## 贡献指南

1. Fork项目
2. 创建特性分支
3. 提交更改
4. 推送到分支
5. 创建Pull Request

## 代码规范

- C代码：遵循ESP-IDF编码规范
- Dart代码：遵循Flutter/Dart风格指南
- 提交信息：使用清晰的描述性信息
