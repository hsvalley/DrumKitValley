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
#include "tcp_server.h"
#include "config_manager.h"
#include "sound_bank.h"

#define CONFIG_MODE_GPIO 10

static const char *TAG = "MAIN";

system_config_t g_config;
audio_mixer_t g_mixer;
bool g_config_mode = false;
uint8_t g_detecting_state = 0;
uint8_t g_detect_mac[6];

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
            break;
        }
    }

    if (device == NULL) {
        ESP_LOGW(TAG, "Device config not found, MAC: %s", mac_str);

        if (g_config_mode) {
            if (g_detecting_state == 0) {
                if (event->angle < 50) {
                    g_detecting_state = 1;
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
                    g_detecting_state = 0;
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
                g_detecting_state = 0;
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
}

static void audio_output_task(void *pvParameters)
{
    int16_t output_buffer[BUFFER_SIZE];
    size_t bytes_written;

    ESP_LOGI(TAG, "Audio output task started");

    while (1) {
        audio_mixer_process(&g_mixer, output_buffer, BUFFER_SIZE);

        esp_err_t ret = i2s_output_write(output_buffer, BUFFER_SIZE, &bytes_written);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "I2S write failed");
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== DrumKit Hub start ===");

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << CONFIG_MODE_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    int gpio_level = gpio_get_level(CONFIG_MODE_GPIO);
    g_config_mode = true; /* TODO: change back to (gpio_level == 0) when hardware strap is ready. */

    ESP_LOGI(TAG, "GPIO%d level: %d, mode: %s",
             CONFIG_MODE_GPIO,
             gpio_level,
             g_config_mode ? "config" : "normal");

    ESP_ERROR_CHECK(config_manager_init());
    config_load(&g_config);

    audio_mixer_init(&g_mixer);
    audio_mixer_set_volume(&g_mixer, g_config.master_volume);

    ESP_ERROR_CHECK(i2s_output_init());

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

    ESP_LOGI(TAG, "All modules initialized");
    ESP_LOGI(TAG, "Current config - volume:%d%%, preset:%d, devices:%d",
             g_config.master_volume, g_config.preset_id, g_config.device_count);

    xTaskCreate(audio_output_task, "audio_output", 4096, NULL, 10, NULL);

    ESP_LOGI(TAG, "System running");
}
