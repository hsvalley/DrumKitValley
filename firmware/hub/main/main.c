#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "driver/gpio.h"
#include "wifi_ap.h"
#include "espnow_receiver.h"
#include "audio_mixer.h"
#include "i2s_output.h"
#include "ms7126.h"
#include "tcp_server.h"
#include "config_manager.h"
#include "sound_bank.h"

#define CONFIG_MODE_GPIO GPIO_NUM_37
// LED（依据原理图 V1.1 实测连线）：
//   GPIO36 -- R9 1K --> D6 LED-RED      配置状态灯
//   GPIO35 -- R10 1K --> D7 LED-Green   电源灯
// 注意：GPIO12 在本版原理图上没有任何连线（IO12 引脚未引出），不要再使用。
#define POWER_GPIO GPIO_NUM_35
#define CONFIG_STATE_GPIO GPIO_NUM_36

// MS7126 DAC 的配置方式
//   1 = 通过 I2C 写入手册 6.4 节的六步上电配置（"正常模式"路径，MODE 引脚 = 0）
//   0 = 免配置模式（MODE 引脚 = 1）：芯片不使用 I2C、无需任何寄存器配置。
//       ★ 该模式的硬件要求：IIC_SCL 引脚必须保持【低电平】。
//         本板 SCL 有 10K 上拉，故由 app_main 开头主动拉低（见下方 SCL 拉低代码）。
// 本板 MODE 由 R241 上拉到 3V3 → MODE=1 → 走免配置路径。这也是 I2C 扫描不到器件的原因。
#define MS7126_USE_I2C   0

// 掉电（brownout）排查用诊断开关：置 1 时把 MS7126 一直按在复位（RSTN=0），
// 隔离它在 3V3 上的电流消耗。若置 1 后板子不再 brownout 重启，说明 3V3 余量
// 是被 MS7126 吃掉的。注意：置 1 时没有声音（芯片处于复位）。
#define MS7126_HOLD_IN_RESET  0

static const char *TAG = "MAIN";
static bool s_ms7126_i2c_ok = false;

system_config_t g_config;
audio_mixer_t g_mixer;
bool g_config_mode = false;
uint8_t g_detecting_state = 0;
uint8_t g_detect_mac[6];
TickType_t g_detect_started_tick = 0;

static void reset_device_detection(void)
{
    g_detecting_state = 0;
    g_detect_started_tick = 0;
    memset(g_detect_mac, 0, sizeof(g_detect_mac));
}

static esp_err_t led_gpio_init(gpio_num_t gpio_num)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << gpio_num),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    esp_err_t ret = gpio_config(&io_conf);
    if (ret == ESP_OK) {
        ret = gpio_set_level(gpio_num, 0);
    }

    return ret;
}

static esp_err_t led_set_state(gpio_num_t gpio_num, bool on)
{
    return gpio_set_level(gpio_num, on ? 1 : 0);
}

static void drum_event_callback(const uint8_t *mac_addr, const espnow_drum_event_t *event)
{
    char mac_str[18];
    snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);

    ESP_LOGI(TAG, "Drum event - MAC:%s, angle:%d, velocity:%d",
             mac_str, event->angle, event->velocity);

    device_config_t *device = NULL;
    for (int i = 0; i < g_config.device_count; i++) {
        if (strcasecmp(g_config.devices[i].mac, mac_str) == 0) {
            device = &g_config.devices[i];
            ESP_LOGI(TAG, "Found device config for MAC: %s", mac_str);
            break;
        }
    }

    if (device == NULL) {
        ESP_LOGW(TAG, "Device config not found, MAC: %s", mac_str);

        if (g_config_mode) {
            if (g_detecting_state != 0 &&
                (xTaskGetTickCount() - g_detect_started_tick) > pdMS_TO_TICKS(5000)) {
                reset_device_detection();
            }
            if (g_detecting_state == 0) {
                if (event->angle < 50) {
                    g_detecting_state = 1;
                    g_detect_started_tick = xTaskGetTickCount();
                    memcpy(g_detect_mac, mac_addr, 6);
                    ESP_LOGI(TAG, "Detected new device, MAC: %s", mac_str);
                } else {
                    ESP_LOGI(TAG, "Detected device, waiting for downward motion");
                }
            } else if (g_detecting_state == 1) {
                if (event->angle > 50 && event->angle < 130 && memcmp(g_detect_mac, mac_addr, 6) == 0) {
                    g_detecting_state = 2;
                    ESP_LOGI(TAG, "Detected horizontal motion, MAC: %s", mac_str);
                } else {
                    ESP_LOGI(TAG, "Motion did not match step 2, reset detection");
                    reset_device_detection();
                }
            } else if (g_detecting_state == 2) {
                if (event->angle > 130 && memcmp(g_detect_mac, mac_addr, 6) == 0) {
                    ESP_LOGI(TAG, "Device detection complete, adding MAC: %s", mac_str);
                    if (g_config.device_count < MAX_DEVICES) {
                        device_config_t *new_device = &g_config.devices[g_config.device_count++];
                        memset(new_device, 0, sizeof(*new_device));
                        snprintf(new_device->mac, sizeof(new_device->mac), "%s", mac_str);
                        snprintf(new_device->name, sizeof(new_device->name), "Unconfigured Device");
                        new_device->drum_type = 0;
                        new_device->volume = 100;
                        new_device->sensitivity = 75;
                        new_device->configured = false;
                        config_save(&g_config);

                        ESP_LOGI(TAG, "Device added, count: %d", g_config.device_count);
                    } else {
                        ESP_LOGW(TAG, "Device list is full");
                    }
                } else {
                    ESP_LOGI(TAG, "Detected another device, reset detection");
                }
                reset_device_detection();
            }
        }
        return;
    }

    if (!device->configured) {
        ESP_LOGI(TAG, "Device not configured by app, ignoring hit: %s", mac_str);
        return;
    }

    uint32_t length;
    uint8_t drum_type = device->drum_type;
    const int16_t *audio_data = sound_bank_get_audio(g_config.preset_id,
                                                     drum_type,
                                                     &length);

    uint32_t scaled_velocity = event->velocity;
    scaled_velocity = (scaled_velocity * device->sensitivity) / 75;
    if (scaled_velocity > 127) {
        scaled_velocity = 127;
    }
    scaled_velocity = (scaled_velocity * device->volume) / 100;
    if (scaled_velocity > 127) {
        scaled_velocity = 127;
    }

    audio_mixer_trigger_sound(&g_mixer, audio_data, length, (uint8_t)scaled_velocity);

    // 诊断：确认触发到混音器的数据非零（若 vel=0 或 samples=0，则不会有声音）
    ESP_LOGI(TAG, "Trigger: drum_type=%u samples=%lu vel=%lu (raw=%u sens=%u dev_vol=%u master=%u preset=%u)",
             drum_type, (unsigned long)length, (unsigned long)scaled_velocity,
             event->velocity, device->sensitivity, device->volume,
             g_config.master_volume, g_config.preset_id);
}

static void audio_output_task(void *pvParameters)
{
    int16_t mono_buffer[BUFFER_SIZE];
    int32_t stereo_buffer[BUFFER_SIZE * 2];
    size_t bytes_written;

    ESP_LOGI(TAG, "Audio output task started");

    while (1) {
        audio_mixer_process(&g_mixer, mono_buffer, BUFFER_SIZE);

        // 单声道混音 -> 立体声：左右声道复制相同数据，适配立体声 DAC MS7126。
        // 16bit 样本左移 16 位，得到左对齐于 32bit 槽位的 24bit 数据（低 8bit 补零）。
        for (int i = 0; i < BUFFER_SIZE; i++) {
            int32_t sample = (int32_t)mono_buffer[i] << 16;
            stereo_buffer[i * 2] = sample;
            stereo_buffer[i * 2 + 1] = sample;
        }

        esp_err_t ret = i2s_output_write(stereo_buffer, BUFFER_SIZE * 2, &bytes_written);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "I2S write failed");
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== DrumKit Hub start ===");

#if !MS7126_USE_I2C
    // 【关键】MS7126 免配置模式（MODE=1）要求 IIC_SCL(pin20) 保持低电平。
    // 本板 SCL 经 10K 上拉到 3V3，所以必须按这个顺序做：
    //   ① 先把 SCL 拉低；② 再用 RSTN 复位芯片，让它带着 SCL=0 重新进入免配置模式。
    // （上电到 app_main 之间约 690ms 内 SCL 是高，靠这次 RSTN 复位重新采样来纠正。）
    {
        gpio_config_t scl_low = {
            .pin_bit_mask = 1ULL << MS7126_I2C_SCL_PIN,
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        gpio_config(&scl_low);
        gpio_set_level(MS7126_I2C_SCL_PIN, 0);

        gpio_config_t rst_pin = {
            .pin_bit_mask = 1ULL << MS7126_RSTN_PIN,
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        gpio_config(&rst_pin);

        gpio_set_level(MS7126_RSTN_PIN, 0);          // RSTN 低有效：复位
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(MS7126_RSTN_PIN, 1);          // 释放复位（此时 SCL 已为低）
        vTaskDelay(pdMS_TO_TICKS(100));

        ESP_LOGW(TAG, "MS7126 no-config: SCL(GPIO%d)=LOW then RSTN(GPIO%d) pulsed 0->1",
                 MS7126_I2C_SCL_PIN, MS7126_RSTN_PIN);
    }
#endif

    led_gpio_init(POWER_GPIO);
    led_gpio_init(CONFIG_STATE_GPIO);
    led_set_state(POWER_GPIO, true);
    led_set_state(CONFIG_STATE_GPIO, false);
    vTaskDelay(pdMS_TO_TICKS(1000)); // 等待GPIO状态稳定

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << CONFIG_MODE_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    int gpio_level = gpio_get_level(CONFIG_MODE_GPIO);
    g_config_mode = (gpio_level == 0) ? true : false;

    led_set_state(CONFIG_STATE_GPIO, g_config_mode);
    ESP_LOGI(TAG, "GPIO%d level: %d, mode: %s",
             CONFIG_MODE_GPIO,
             gpio_level,
             g_config_mode ? "config" : "normal");

    ESP_ERROR_CHECK(config_manager_init());
    config_load(&g_config);

    audio_mixer_init(&g_mixer);
    audio_mixer_set_volume(&g_mixer, g_config.master_volume);

    ESP_ERROR_CHECK(i2s_output_init());
#if MS7126_USE_I2C
    // 配置 DAC，保持静音等待 RF 校准完成
    s_ms7126_i2c_ok = (ms7126_init() == ESP_OK);
    if (!s_ms7126_i2c_ok) {
        ESP_LOGW(TAG, "MS7126 not reachable over I2C - continuing with chip default configuration");
    }
#else
    // 免配置路径：不初始化 I2C，也不驱动 GPIO40/41/42。
    // 三根线由外部 10K 上拉到 3V3，保持总线空闲并释放 RSTN，芯片自行上电工作。
    ESP_LOGW(TAG, "MS7126 I2C config disabled (MS7126_USE_I2C=0) - chip runs on its defaults");
#if MS7126_HOLD_IN_RESET
    // 诊断：把 RSTN 按住不放，隔离 MS7126 的 3V3 电流消耗（此时无音频输出）
    gpio_config_t hold_rst = {
        .pin_bit_mask = 1ULL << GPIO_NUM_40,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&hold_rst);
    gpio_set_level(GPIO_NUM_40, 0);
    ESP_LOGW(TAG, "DIAG: MS7126 held in reset (RSTN=0), audio disabled");
#endif
#endif

    if (g_config_mode) {
        ESP_LOGI(TAG, "Starting config mode");

        ESP_ERROR_CHECK(wifi_ap_init());

        uint8_t channel;
        ESP_ERROR_CHECK(wifi_ap_get_channel(&channel));
        ESP_LOGI(TAG, "WiFi channel: %d", channel);

        ESP_ERROR_CHECK(espnow_receiver_init(drum_event_callback));
        ESP_ERROR_CHECK(tcp_server_init());

        ESP_LOGI(TAG, "Config mode started: WiFi AP and TCP server are running");
    } else {
        ESP_LOGI(TAG, "Starting normal mode");

        ESP_ERROR_CHECK(wifi_espnow_init());

        uint8_t channel;
        ESP_ERROR_CHECK(wifi_ap_get_channel(&channel));
        ESP_LOGI(TAG, "WiFi channel: %d", channel);

        ESP_ERROR_CHECK(espnow_receiver_init(drum_event_callback));

        ESP_LOGI(TAG, "Normal mode started: ESP-NOW is running");
    }

    // RF calibration can cause a short current surge; unmute the DAC only after WiFi is ready.
    vTaskDelay(pdMS_TO_TICKS(200));
#if MS7126_USE_I2C
    if (s_ms7126_i2c_ok) {
        ESP_ERROR_CHECK(ms7126_set_mute(false));
    }
#endif

    ESP_LOGI(TAG, "All modules initialized");
    ESP_LOGI(TAG, "Current config - volume:%d%%, preset:%d, devices:%d",
             g_config.master_volume, g_config.preset_id, g_config.device_count);

    xTaskCreate(audio_output_task, "audio_output", 8192, NULL, 10, NULL);

    ESP_LOGI(TAG, "System running");
}
