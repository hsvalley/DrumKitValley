# 通信协议规范

## ESP-NOW 协议（endpoint -> hub）

endpoint 通过 ESP-NOW 向 hub 发送打击动作数据。当前数据包固定为 2 字节：

```c
typedef struct {
    uint8_t velocity;  // 打击力度，0-127
    uint8_t angle;     // 与重力向量夹角，0-180
} __attribute__((packed)) espnow_drum_event_t;
```

hub 在配置模式下使用动作组合识别新 endpoint：向下、水平、向上三次动作来自同一个 MAC 后，hub 将该 MAC 保存为待配置设备，APP 刷新设备列表即可看到 `configured=false` 的加入请求。

## TCP 协议（APP <-> hub）

TCP 消息使用 JSON，一行一帧，以 `\n` 结尾。

请求格式：

```json
{"cmd":"command_name","seq":1,"params":{}}
```

响应格式：

```json
{"cmd":"command_name","seq":1,"status":"ok","data":{}}
```

错误响应：

```json
{"cmd":"command_name","seq":1,"status":"error","error":"invalid_params"}
```

## 设备对象

设备以 MAC 地址作为主要索引标识：

```json
{
  "name": "Snare Pad",
  "mac": "AA:BB:CC:DD:EE:01",
  "drum_type": 1,
  "volume": 100,
  "sensitivity": 75,
  "configured": true,
  "battery": 100,
  "rssi": -50,
  "last_seen": 0
}
```

`drum_type`: `0=底鼓/Kick`, `1=军鼓/Snare`, `2=开镲/OpenHat`, `3=闭镲/HiHat`, `4=通鼓/Tom`, `5=吊镲/Crash`。当前设计为一个 endpoint 绑定一种鼓。

## 命令

### get_devices

获取设备列表，也用于 APP 查看 hub 检测到的待配置 endpoint。

```json
{"cmd":"get_devices","seq":1,"params":{}}
```

### get_config

获取全局配置和设备配置。

```json
{"cmd":"get_config","seq":2,"params":{}}
```

返回数据包含：

```json
{
  "volume": 80,
  "preset_id": 0,
  "devices": []
}
```

### set_device_config

按 MAC 保存设备配置，并将设备标记为已配置。

```json
{
  "cmd": "set_device_config",
  "seq": 3,
  "params": {
    "mac": "AA:BB:CC:DD:EE:01",
    "name": "Snare Pad",
    "drum_type": 1,
    "volume": 100,
    "sensitivity": 75
  }
}
```

### remove_device

按 MAC 移除设备。

```json
{"cmd":"remove_device","seq":4,"params":{"mac":"AA:BB:CC:DD:EE:01"}}
```

### set_volume

设置全局主音量，范围 0-100。

```json
{"cmd":"set_volume","seq":5,"params":{"volume":80}}
```

### set_sound_preset

设置全局音色组。

```json
{"cmd":"set_sound_preset","seq":6,"params":{"preset_id":0}}
```

### set_sensitivity

按 MAC 设置设备灵敏度。

```json
{"cmd":"set_sensitivity","seq":7,"params":{"mac":"AA:BB:CC:DD:EE:01","sensitivity":75}}
```

## 连接参数

- IP: `192.168.4.1`
- Port: `8080`
- WiFi SSID: `DrumKitValley`
- WiFi password: `12345678`
