# 通信协议规范

## ESP-NOW协议（端点→中心）

### 数据包格式

固定大小：2字节（简化版）

```c
typedef struct {
    uint8_t direction;        // 运动方向（向下、向上或横向）
    uint8_t velocity;         // 击打力度
} __attribute__((packed)) espnow_drum_event_t;
```

### 字段说明

- **direction**：击打方向枚举（从加速度传感器检测）
  - 0: DRUM_DIR_DOWN - 向下击打（与重力同向，0-45度）
  - 1: DRUM_DIR_HORIZONTAL - 水平击打（45-135度）
  - 2: DRUM_DIR_UP - 向上击打（与重力反向，135-180度）
  - 3: DRUM_DIR_UNKNOWN - 未知方向
- **velocity**：击打力度，遵循MIDI标准（0-127）

## TCP协议（APP↔中心）

### 基础格式

基于JSON的请求-响应模式，每条消息以换行符（\n）结尾。

### 请求格式

```json
{
    "cmd": "command_name",
    "seq": 12345,
    "params": {
        // 命令参数
    }
}
```

### 响应格式

```json
{
    "cmd": "command_name",
    "seq": 12345,
    "status": "ok",
    "data": {
        // 响应数据
    }
}
```

或错误响应：

```json
{
    "cmd": "command_name",
    "seq": 12345,
    "status": "error",
    "error": "错误描述信息"
}
```

## 命令列表

### 1. get_devices - 获取设备列表

**请求：**
```json
{
    "cmd": "get_devices",
    "seq": 1
}
```

**响应：**
```json
{
    "cmd": "get_devices",
    "seq": 1,
    "status": "ok",
    "data": {
        "devices": [
            {
                "id": 1,
                "name": "Drum Stick L",
                "mac": "AA:BB:CC:DD:EE:01",
                "drum_type": 0,
                "battery": 85,
                "rssi": -45,
                "last_seen": 1234567890
            }
        ]
    }
}
```

### 2. pair_device - 配对新设备

**请求：**
```json
{
    "cmd": "pair_device",
    "seq": 2,
    "params": {
        "mac": "AA:BB:CC:DD:EE:01",
        "name": "Drum Stick L",
        "drum_type": 0
    }
}
```

**响应：**
```json
{
    "cmd": "pair_device",
    "seq": 2,
    "status": "ok",
    "data": {
        "device_id": 1
    }
}
```

### 3. set_sound_preset - 设置音色组

**请求：**
```json
{
    "cmd": "set_sound_preset",
    "seq": 3,
    "params": {
        "preset_id": 0
    }
}
```

**参数说明：**
- preset_id: 0=Rock, 1=Jazz, 2=Electronic

**响应：**
```json
{
    "cmd": "set_sound_preset",
    "seq": 3,
    "status": "ok"
}
```

### 4. set_sensitivity - 设置灵敏度

**请求：**
```json
{
    "cmd": "set_sensitivity",
    "seq": 4,
    "params": {
        "device_id": 1,
        "sensitivity": 75
    }
}
```

**参数说明：**
- sensitivity: 0-100，数值越大越灵敏

**响应：**
```json
{
    "cmd": "set_sensitivity",
    "seq": 4,
    "status": "ok"
}
```

### 5. set_volume - 设置音量

**请求：**
```json
{
    "cmd": "set_volume",
    "seq": 5,
    "params": {
        "volume": 80
    }
}
```

**参数说明：**
- volume: 0-100

**响应：**
```json
{
    "cmd": "set_volume",
    "seq": 5,
    "status": "ok"
}
```

### 6. get_config - 获取配置

**请求：**
```json
{
    "cmd": "get_config",
    "seq": 6
}
```

**响应：**
```json
{
    "cmd": "get_config",
    "seq": 6,
    "status": "ok",
    "data": {
        "volume": 80,
        "preset_id": 0,
        "devices": [
            {
                "id": 1,
                "name": "Drum Stick L",
                "sensitivity": 75,
                "drum_type": 0
            }
        ]
    }
}
```

### 7. remove_device - 移除设备

**请求：**
```json
{
    "cmd": "remove_device",
    "seq": 7,
    "params": {
        "device_id": 1
    }
}
```

**响应：**
```json
{
    "cmd": "remove_device",
    "seq": 7,
    "status": "ok"
}
```

## 错误码

| 错误信息 | 说明 |
|---------|------|
| "invalid_command" | 未知命令 |
| "invalid_params" | 参数错误 |
| "device_not_found" | 设备不存在 |
| "device_limit_reached" | 设备数量已达上限 |
| "nvs_error" | 配置存储失败 |
| "internal_error" | 内部错误 |

## 连接参数

- **IP地址**：192.168.4.1（中心设备AP地址）
- **端口**：8080
- **WiFi SSID**：DrumKitValley
- **WiFi密码**：12345678
