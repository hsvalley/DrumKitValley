#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

// WiFi AP配置
#define WIFI_SSID "DrumKitValley"
#define WIFI_PASSWORD "12345678"
#define WIFI_CHANNEL 1
#define WIFI_MAX_CONNECTIONS 4

// TCP服务器配置
#define TCP_SERVER_PORT 8080
#define TCP_MAX_CLIENTS 2

// I2S配置
// #define I2S_SAMPLE_RATE 48000
// #define I2S_BCK_PIN 16
// #define I2S_WS_PIN 17
// #define I2S_DATA_PIN 18

// 音频混音器配置
#define MAX_VOICES 8
#define BUFFER_SIZE 512

// 设备配置
#define MAX_DEVICES 8
#define MAX_NAME_LENGTH 32
#define MAX_MAC_LENGTH 18

// 鼓类型定义
#define DRUM_TYPE_KICK 0
#define DRUM_TYPE_SNARE 1
#define DRUM_TYPE_OPENHAT 2
#define DRUM_TYPE_HIHAT 3
#define DRUM_TYPE_TOM 4
#define DRUM_TYPE_CRASH 5
#define DRUM_TYPE_MAX DRUM_TYPE_CRASH

#endif // CONFIG_H
