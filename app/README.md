# DrumKit Valley APP

无线电子架子鼓控制APP，基于Flutter开发，支持Android和iOS。

## 功能特性

- 连接到中心设备（WiFi AP）
- 设备管理（查看、配对、移除）
- 音量控制
- 音色选择（Rock、Jazz、Electronic）
- 灵敏度调节
- 实时状态显示

## 开发环境

- Flutter 3.0+
- Dart 3.0+

## 安装依赖

```bash
flutter pub get
```

## 运行

### Android
```bash
flutter run
```

### iOS
```bash
flutter run
```

## 构建

### Android APK
```bash
flutter build apk --release
```

### iOS IPA
```bash
flutter build ios --release
```

## 连接说明

1. 确保手机已连接到中心设备的WiFi AP
   - SSID: DrumKitValley
   - 密码: 12345678

2. 打开APP，点击连接按钮

3. 连接成功后即可进行配置和控制

## 项目结构

```
lib/
├── main.dart                 # 应用入口
├── models/                   # 数据模型
│   ├── device_info.dart
│   ├── drum_config.dart
│   └── sound_preset.dart
├── services/                 # 业务逻辑
│   ├── tcp_client.dart
│   ├── device_manager.dart
│   └── config_service.dart
├── screens/                  # 界面页面
│   ├── home_screen.dart
│   ├── device_list_screen.dart
│   ├── sound_select_screen.dart
│   └── settings_screen.dart
└── widgets/                  # 自定义组件
    ├── volume_control.dart
    ├── device_card.dart
    └── sensitivity_slider.dart
```

## 许可证

MIT License
