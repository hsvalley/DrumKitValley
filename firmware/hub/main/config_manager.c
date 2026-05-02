#include "config_manager.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "CONFIG_MANAGER";
static const char *NVS_NAMESPACE = "drumkit";

esp_err_t config_manager_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_LOGI(TAG, "配置管理器初始化完成");
    return ret;
}

esp_err_t config_load(system_config_t *config)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "打开NVS失败，使用默认配置");
        config_set_default(config);
        return err;
    }

    size_t size = sizeof(system_config_t);
    err = nvs_get_blob(handle, "config", config, &size);
    nvs_close(handle);

    if (err != ESP_OK) {
        ESP_LOGW(TAG, "读取配置失败，使用默认配置");
        config_set_default(config);
        return err;
    }

    if (config->device_count > MAX_DEVICES) {
        config->device_count = MAX_DEVICES;
    }
    for (int i = 0; i < config->device_count; i++) {
        device_config_t *device = &config->devices[i];
        bool invalid_config = (device->volume > 100 || device->drum_type > 5);
        if (device->volume > 100) {
            device->volume = 100;
        }
        if (device->sensitivity > 100) {
            device->sensitivity = 75;
        }
        if (device->drum_type > 5) {
            device->drum_type = 0;
        }
        if (invalid_config) {
            device->configured = false;
        }
    }

    ESP_LOGI(TAG, "配置加载成功 - 音量:%d%%, 音色组:%d, 设备数:%d",
             config->master_volume, config->preset_id, config->device_count);
    return ESP_OK;
}

esp_err_t config_save(const system_config_t *config)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "打开NVS失败");
        return err;
    }

    err = nvs_set_blob(handle, "config", config, sizeof(system_config_t));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "写入配置失败");
        nvs_close(handle);
        return err;
    }

    err = nvs_commit(handle);
    nvs_close(handle);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "配置保存成功");
    }
    return err;
}

void config_set_default(system_config_t *config)
{
    memset(config, 0, sizeof(system_config_t));
    config->master_volume = 80;
    config->preset_id = 0;
    config->device_count = 0;
    ESP_LOGI(TAG, "已设置默认配置");
}
