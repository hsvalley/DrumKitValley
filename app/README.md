# DrumKit Valley

DrumKit Valley 是一款用于无线电子架子鼓系统的控制 App，基于 Flutter 开发，当前项目已配置 Android 打包流程。

## 适用场景

本 App 用于连接架子鼓主机，并完成以下操作：

- 连接鼓机主机的 Wi-Fi 热点
- 查看当前已连接的端点设备
- 为端点设备分配鼓位
- 调整单个设备的音量和灵敏度
- 切换整套鼓的音色预设
- 调整系统总音量

## 使用前准备

使用前请先确认：

- 架子鼓主机已经开机
- 手机已连接到主机发出的 Wi-Fi
- 主机控制地址为 `192.168.4.1`
- 主机监听端口为 `8080`

如果你的硬件仍使用默认网络配置，一般连接信息如下：

- Wi-Fi 名称：`DrumKitValley`
- Wi-Fi 密码：`12345678`

## 使用步骤

### 1. 连接主机

打开 App 后，首页右上角会显示 Wi-Fi 图标。

- 红色或断开图标：当前未连接主机
- 绿色图标：已连接主机

如果尚未连接：

1. 先让手机连接主机 Wi-Fi
2. 打开 App
3. 点击首页的“连接”按钮，或右上角 Wi-Fi 图标

连接成功后，App 会自动读取当前设备列表和配置。

### 2. 设备管理

进入首页的“设备管理”后，可以看到当前已接入的端点设备列表。

每个设备通常包含以下信息：

- 设备名称
- MAC 地址
- 鼓位类型
- 音量
- 灵敏度
- 是否已完成配置
- 电池电量
- 信号强度

你可以对设备进行以下操作：

- 点击设备卡片：编辑该设备配置
- 点击刷新按钮：重新获取设备列表
- 删除设备：将该设备从当前配置中移除

编辑设备时可设置：

- 设备名称
- 鼓位类型
- 单设备音量
- 灵敏度

当前支持的鼓位类型包括：

- `Kick`
- `Snare`
- `OpenHat`
- `HiHat`
- `Tom`
- `Crash`

### 3. 音色选择

进入“音色选择”页面后，可以切换整套鼓的预设音色。

当前内置预设包括：

- `Rock`
- `Jazz`
- `Electronic`

点击任意音色后，配置会立即发送到主机并生效。

### 4. 设置

进入“设置”页面后，可以进行以下操作：

- 调整系统总音量
- 查看应用版本信息

总音量范围为 `0%` 到 `100%`。

## 常见问题

### 无法连接主机

如果首页一直提示未连接，请按下面顺序检查：

1. 手机是否已经连接到主机 Wi-Fi
2. 主机是否正常开机
3. 主机 IP 是否为 `192.168.4.1`
4. 主机服务端口是否为 `8080`
5. 手机是否限制了 App 的局域网访问权限

### 连接成功但没有设备

这通常表示 App 已连接到主机，但主机当前没有发现可用端点。请检查：

- 端点设备是否已通电
- 端点设备是否已经完成配对
- 端点设备是否在主机有效通信范围内

### 修改后没有生效

App 的配置修改会通过 TCP 命令实时发送到主机。如果没有生效，请优先检查：

- 主机是否仍保持在线
- Wi-Fi 是否中途断开
- 主机端是否正确实现了对应命令

当前 App 会使用以下命令与主机通信：

- `get_devices`
- `get_config`
- `set_volume`
- `set_sound_preset`
- `set_device_config`
- `set_sensitivity`
- `remove_device`

## 开发与运行

### 环境要求

- Flutter `3.x`
- Dart `3.x`
- Android SDK

当前项目本地配置示例：

- Flutter SDK：`D:\FlutterSDK\flutter_windows_3.41.1-stable\flutter`
- Android SDK：`D:\android\sdk`

### 安装依赖

```powershell
flutter pub get
```

### 调试运行

```powershell
flutter run
```

## 构建 APK

### 调试或测试打包

```powershell
flutter build apk --release
```

输出文件：

```text
build\app\outputs\flutter-apk\app-release.apk
```

### 正式签名打包

项目已经支持通过 `android/key.properties` 读取签名配置。

需要准备：

- `android/drumkit-valley-release.jks` 或你自己的 keystore 文件
- `android/key.properties`

`android/key.properties` 示例：

```properties
storePassword=YOUR_STORE_PASSWORD
keyPassword=YOUR_KEY_PASSWORD
keyAlias=YOUR_KEY_ALIAS
storeFile=drumkit-valley-release.jks
```

签名配置完成后执行：

```powershell
flutter clean
flutter pub get
flutter build apk --release
```

## 项目结构

```text
lib/
  main.dart
  models/
  screens/
  services/
  widgets/
android/
  app/
  key.properties.example
```
