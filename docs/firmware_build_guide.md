# ESP32固件编译和烧录指南

## 📋 前置要求

### 1. 安装ESP-IDF

**Windows系统**:

1. **下载ESP-IDF安装器**:
   - 访问: https://dl.espressif.com/dl/esp-idf/
   - 下载: `esp-idf-tools-setup-x.x.x.exe`

2. **运行安装器**:
   - 选择ESP-IDF版本: **v5.0或更高**
   - 安装路径: `C:\Espressif\`
   - 勾选: Python, Git, ESP-IDF

3. **验证安装**:
   ```bash
   # 打开 "ESP-IDF x.x CMD" 或 "ESP-IDF x.x PowerShell"
   idf.py --version
   ```

**Linux/Mac系统**:

```bash
# 1. 安装依赖
sudo apt-get install git wget flex bison gperf python3 python3-pip python3-venv cmake ninja-build ccache libffi-dev libssl-dev dfu-util libusb-1.0-0

# 2. 克隆ESP-IDF
mkdir -p ~/esp
cd ~/esp
git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
git checkout v5.0

# 3. 安装工具
./install.sh esp32,esp32c3,esp32s3

# 4. 设置环境变量
. $HOME/esp/esp-idf/export.sh

# 5. 添加到.bashrc（可选）
echo 'alias get_idf=". $HOME/esp/esp-idf/export.sh"' >> ~/.bashrc
```

### 2. 安装USB驱动

**Windows**:
- ESP32-C3/S3通常使用内置USB，无需额外驱动
- 如果使用CP2102/CH340: 下载对应驱动

**Linux**:
```bash
# 添加用户到dialout组（避免需要sudo）
sudo usermod -a -G dialout $USER
# 注销后重新登录生效
```

### 3. 硬件连接

**端点设备（ESP32-C3）**:
- USB连接到电脑
- 确认COM口（Windows）或 /dev/ttyUSB0（Linux）

**中心设备（ESP32-S3）**:
- USB连接到电脑
- 确认COM口

## 🔨 编译固件

### 端点设备固件（ESP32-C3）

```bash
# 1. 进入项目目录
cd d:\workspace\DrumKitValley\firmware\endpoint

# 2. 设置目标芯片（首次需要）
idf.py set-target esp32c3

# 3. 配置项目（可选）
idf.py menuconfig
# 按需修改配置，通常使用默认值即可
# 按 Q 退出，Y 保存

# 4. 编译
idf.py build

# 编译成功后会显示:
# Project build complete. To flash, run:
# idf.py -p (PORT) flash
```

### 中心设备固件（ESP32-S3）

```bash
# 1. 进入项目目录
cd d:\workspace\DrumKitValley\firmware\hub

# 2. 设置目标芯片（首次需要）
idf.py set-target esp32s3

# 3. 编译
idf.py build
```

## 📥 烧录固件

### 方法1: 使用idf.py（推荐）

**端点设备**:
```bash
cd d:\workspace\DrumKitValley\firmware\endpoint

# Windows
idf.py -p COM3 flash

# Linux/Mac
idf.py -p /dev/ttyUSB0 flash

# 烧录并监控串口
idf.py -p COM3 flash monitor
```

**中心设备**:
```bash
cd d:\workspace\DrumKitValley\firmware\hub

# Windows
idf.py -p COM4 flash

# Linux/Mac
idf.py -p /dev/ttyUSB1 flash monitor
```

### 方法2: 使用提供的脚本

**端点设备**:
```bash
cd d:\workspace\DrumKitValley\tools

# Windows (Git Bash)
./flash_endpoint.sh COM3

# Linux/Mac
./flash_endpoint.sh /dev/ttyUSB0
```

**中心设备**:
```bash
cd d:\workspace\DrumKitValley\tools

# Windows (Git Bash)
./flash_hub.sh COM4

# Linux/Mac
./flash_hub.sh /dev/ttyUSB1
```

### 方法3: 分步烧录

```bash
# 1. 擦除Flash（可选，首次烧录推荐）
idf.py -p COM3 erase-flash

# 2. 仅烧录（不编译）
idf.py -p COM3 flash

# 3. 仅监控串口
idf.py -p COM3 monitor
```

## 🔍 查找COM口

### Windows

**方法1: 设备管理器**
1. Win + X → 设备管理器
2. 展开"端口(COM和LPT)"
3. 查找"USB Serial Port (COMx)"

**方法2: 命令行**
```powershell
# PowerShell
Get-WmiObject Win32_SerialPort | Select-Object Name,DeviceID
```

### Linux/Mac

```bash
# 列出所有串口设备
ls /dev/tty*

# 查找USB串口
ls /dev/ttyUSB*
ls /dev/ttyACM*

# 查看设备信息
dmesg | grep tty
```

## ⚙️ 配置选项

### 修改设备配置

编辑配置文件:
- 端点设备: [firmware/endpoint/main/config.h](d:\workspace\DrumKitValley\firmware\endpoint\main\config.h)
- 中心设备: [firmware/hub/main/config.h](d:\workspace\DrumKitValley\firmware\hub\main\config.h)

**端点设备配置示例**:
```c
#define DEVICE_ID 1              // 设备ID（1-8）
#define DRUM_TYPE 0              // 0=Kick, 1=Snare, 2=OpenHat, 3=HiHat, 4=Tom, 5=Crash
#define ACCEL_THRESHOLD 2.0f     // 加速度阈值
```

**中心设备配置示例**:
```c
#define WIFI_SSID "DrumKitValley"
#define WIFI_PASSWORD "12345678"
#define TCP_SERVER_PORT 8080
```

修改后需要重新编译和烧录。

### 使用menuconfig配置

```bash
idf.py menuconfig

# 常用配置项:
# - Component config → ESP32-specific → CPU frequency (建议240MHz)
# - Component config → FreeRTOS → Tick rate (Hz) (默认100)
# - Serial flasher config → Flash size (根据实际芯片选择)
```

## 🐛 故障排除

### 问题1: 找不到串口

**解决方案**:
```bash
# 1. 检查USB连接
# 2. 安装驱动（Windows）
# 3. 添加用户权限（Linux）
sudo usermod -a -G dialout $USER

# 4. 检查设备是否进入下载模式
# 按住BOOT按钮，按一下RESET按钮，松开BOOT
```

### 问题2: 烧录失败

**解决方案**:
```bash
# 1. 擦除Flash后重试
idf.py -p COM3 erase-flash
idf.py -p COM3 flash

# 2. 降低波特率
idf.py -p COM3 -b 115200 flash

# 3. 手动进入下载模式
# 按住BOOT → 按RESET → 松开RESET → 松开BOOT
```

### 问题3: 编译错误

**解决方案**:
```bash
# 1. 清理构建
idf.py fullclean

# 2. 重新设置目标
idf.py set-target esp32c3

# 3. 重新编译
idf.py build

# 4. 检查ESP-IDF版本
idf.py --version  # 需要v5.0+
```

### 问题4: 串口监控乱码

**解决方案**:
```bash
# 设置正确的波特率（默认115200）
idf.py -p COM3 monitor -b 115200

# 或在menuconfig中修改:
# Component config → ESP System Settings → UART console baud rate
```

## 📊 监控和调试

### 查看日志

```bash
# 烧录后自动监控
idf.py -p COM3 flash monitor

# 仅监控（不烧录）
idf.py -p COM3 monitor

# 退出监控: Ctrl + ]
```

### 日志级别

在代码中设置:
```c
esp_log_level_set("TAG_NAME", ESP_LOG_DEBUG);  // 详细日志
esp_log_level_set("TAG_NAME", ESP_LOG_INFO);   // 信息日志
esp_log_level_set("TAG_NAME", ESP_LOG_WARN);   // 警告日志
esp_log_level_set("TAG_NAME", ESP_LOG_ERROR);  // 错误日志
```

### 使用GDB调试

```bash
# 启动OpenOCD（需要JTAG调试器）
openocd -f board/esp32c3-builtin.cfg

# 另一个终端启动GDB
idf.py gdb
```

## 🚀 快速开始流程

### 完整流程（首次使用）

```bash
# 1. 打开ESP-IDF终端（Windows）或设置环境（Linux）
# Windows: 开始菜单 → ESP-IDF x.x CMD
# Linux: . $HOME/esp/esp-idf/export.sh

# 2. 编译端点设备
cd d:\workspace\DrumKitValley\firmware\endpoint
idf.py set-target esp32c3
idf.py build

# 3. 烧录端点设备
idf.py -p COM3 flash monitor

# 4. 编译中心设备（新终端）
cd d:\workspace\DrumKitValley\firmware\hub
idf.py set-target esp32s3
idf.py build

# 5. 烧录中心设备
idf.py -p COM4 flash monitor
```

### 日常开发流程

```bash
# 修改代码后
cd firmware/endpoint  # 或 firmware/hub
idf.py build          # 编译
idf.py -p COM3 flash  # 烧录
idf.py -p COM3 monitor # 查看日志
```

## 📝 常用命令速查

```bash
# 编译相关
idf.py build              # 编译项目
idf.py fullclean          # 清理构建
idf.py set-target esp32c3 # 设置目标芯片
idf.py menuconfig         # 配置菜单

# 烧录相关
idf.py -p COM3 flash                    # 烧录
idf.py -p COM3 flash monitor            # 烧录并监控
idf.py -p COM3 -b 115200 flash          # 指定波特率烧录
idf.py -p COM3 erase-flash              # 擦除Flash

# 监控相关
idf.py -p COM3 monitor                  # 串口监控
idf.py -p COM3 monitor -b 115200        # 指定波特率监控

# 其他
idf.py size                             # 查看固件大小
idf.py size-components                  # 查看各组件大小
idf.py size-files                       # 查看各文件大小
```

## 🎯 下一步

烧录完成后:
1. 查看串口输出，确认设备正常启动
2. 中心设备会创建WiFi热点"DrumKitValley"
3. 使用Flutter APP连接并配置
4. 开始测试击鼓功能

详细的测试流程请参考 [README_CN.md](d:\workspace\DrumKitValley\README_CN.md)
