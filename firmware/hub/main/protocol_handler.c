#include "protocol_handler.h"
#include "config_manager.h"
#include "audio_mixer.h"
#include "esp_log.h"
#include "cJSON.h"
#include <string.h>

static const char *TAG = "PROTOCOL_HANDLER";

// 全局配置和混音器（需要在main.c中初始化）
extern system_config_t g_config;
extern audio_mixer_t g_mixer;

/**
 * @brief 创建响应JSON
 */
static int create_response(const char *cmd, int seq, const char *status,
                          cJSON *data, const char *error,
                          char *response, int max_len)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "cmd", cmd);
    cJSON_AddNumberToObject(root, "seq", seq);
    cJSON_AddStringToObject(root, "status", status);

    if (data) {
        cJSON_AddItemToObject(root, "data", data);
    }
    if (error) {
        cJSON_AddStringToObject(root, "error", error);
    }

    char *json_str = cJSON_PrintUnformatted(root);
    int len = snprintf(response, max_len, "%s\n", json_str);
    cJSON_free(json_str);
    cJSON_Delete(root);

    return len;
}

/**
 * @brief 处理get_devices命令
 */
static int handle_get_devices(int seq, char *response, int max_len)
{
    cJSON *data = cJSON_CreateObject();
    cJSON *devices = cJSON_CreateArray();

    for (int i = 0; i < g_config.device_count; i++) {
        cJSON *device = cJSON_CreateObject();
        cJSON_AddNumberToObject(device, "id", g_config.devices[i].device_id);
        cJSON_AddStringToObject(device, "name", g_config.devices[i].name);
        cJSON_AddStringToObject(device, "mac", g_config.devices[i].mac);
        cJSON_AddNumberToObject(device, "drum_type_down", g_config.devices[i].drum_type_down);
        cJSON_AddNumberToObject(device, "drum_type_up", g_config.devices[i].drum_type_up);
        cJSON_AddNumberToObject(device, "drum_type_horiz", g_config.devices[i].drum_type_horiz);
        cJSON_AddNumberToObject(device, "battery", 100); // 简化实现
        cJSON_AddNumberToObject(device, "rssi", -50);
        cJSON_AddNumberToObject(device, "last_seen", 0);
        cJSON_AddItemToArray(devices, device);
    }

    cJSON_AddItemToObject(data, "devices", devices);
    return create_response("get_devices", seq, "ok", data, NULL, response, max_len);
}

/**
 * @brief 处理set_volume命令
 */
static int handle_set_volume(cJSON *params, int seq, char *response, int max_len)
{
    cJSON *volume_item = cJSON_GetObjectItem(params, "volume");
    if (!volume_item || !cJSON_IsNumber(volume_item)) {
        return create_response("set_volume", seq, "error", NULL, "invalid_params", response, max_len);
    }

    int volume = volume_item->valueint;
    if (volume < 0 || volume > 100) {
        return create_response("set_volume", seq, "error", NULL, "invalid_params", response, max_len);
    }

    g_config.master_volume = volume;
    audio_mixer_set_volume(&g_mixer, volume);
    config_save(&g_config);

    return create_response("set_volume", seq, "ok", NULL, NULL, response, max_len);
}

/**
 * @brief 处理get_config命令
 */
static int handle_get_config(int seq, char *response, int max_len)
{
    cJSON *data = cJSON_CreateObject();
    cJSON_AddNumberToObject(data, "volume", g_config.master_volume);
    cJSON_AddNumberToObject(data, "preset_id", g_config.preset_id);

    cJSON *devices = cJSON_CreateArray();
    for (int i = 0; i < g_config.device_count; i++) {
        cJSON *device = cJSON_CreateObject();
        cJSON_AddNumberToObject(device, "id", g_config.devices[i].device_id);
        cJSON_AddStringToObject(device, "name", g_config.devices[i].name);
        cJSON_AddNumberToObject(device, "sensitivity", g_config.devices[i].sensitivity);
        cJSON_AddNumberToObject(device, "drum_type_down", g_config.devices[i].drum_type_down);
        cJSON_AddNumberToObject(device, "drum_type_up", g_config.devices[i].drum_type_up);
        cJSON_AddNumberToObject(device, "drum_type_horiz", g_config.devices[i].drum_type_horiz);
        cJSON_AddItemToArray(devices, device);
    }
    cJSON_AddItemToObject(data, "devices", devices);

    return create_response("get_config", seq, "ok", data, NULL, response, max_len);
}

int protocol_handler_process(const char *request, int request_len,
                             char *response, int response_max_len)
{
    cJSON *root = cJSON_Parse(request);
    if (!root) {
        ESP_LOGE(TAG, "JSON解析失败");
        return create_response("unknown", 0, "error", NULL, "invalid_json", response, response_max_len);
    }

    cJSON *cmd_item = cJSON_GetObjectItem(root, "cmd");
    cJSON *seq_item = cJSON_GetObjectItem(root, "seq");
    cJSON *params = cJSON_GetObjectItem(root, "params");

    if (!cmd_item || !cJSON_IsString(cmd_item) || !seq_item || !cJSON_IsNumber(seq_item)) {
        cJSON_Delete(root);
        return create_response("unknown", 0, "error", NULL, "invalid_format", response, response_max_len);
    }

    const char *cmd = cmd_item->valuestring;
    int seq = seq_item->valueint;
    int result = 0;

    ESP_LOGI(TAG, "处理命令: %s, seq: %d", cmd, seq);

    if (strcmp(cmd, "get_devices") == 0) {
        result = handle_get_devices(seq, response, response_max_len);
    } else if (strcmp(cmd, "set_volume") == 0) {
        result = handle_set_volume(params, seq, response, response_max_len);
    } else if (strcmp(cmd, "get_config") == 0) {
        result = handle_get_config(seq, response, response_max_len);
    } else if (strcmp(cmd, "set_sound_preset") == 0) {
        cJSON *preset_item = cJSON_GetObjectItem(params, "preset_id");
        if (preset_item && cJSON_IsNumber(preset_item)) {
            g_config.preset_id = preset_item->valueint;
            config_save(&g_config);
            result = create_response(cmd, seq, "ok", NULL, NULL, response, response_max_len);
        } else {
            result = create_response(cmd, seq, "error", NULL, "invalid_params", response, response_max_len);
        }
    } else if (strcmp(cmd, "set_sensitivity") == 0) {
        cJSON *device_id_item = cJSON_GetObjectItem(params, "device_id");
        cJSON *sensitivity_item = cJSON_GetObjectItem(params, "sensitivity");

        if (!device_id_item || !sensitivity_item || !cJSON_IsNumber(device_id_item) || !cJSON_IsNumber(sensitivity_item)) {
            result = create_response(cmd, seq, "error", NULL, "invalid_params", response, response_max_len);
        } else {
            int device_id = device_id_item->valueint;
            int sensitivity = sensitivity_item->valueint;

            // 查找设备
            bool found = false;
            for (int i = 0; i < g_config.device_count; i++) {
      if (g_config.devices[i].device_id == device_id) {
                    g_config.devices[i].sensitivity = sensitivity;
                    config_save(&g_config);
                    found = true;
                    break;
                }
            }

            if (found) {
                result = create_response(cmd, seq, "ok", NULL, NULL, response, response_max_len);
            } else {
                result = create_response(cmd, seq, "error", NULL, "device_not_found", response, response_max_len);
            }
        }
    } else if (strcmp(cmd, "pair_device") == 0) {
        cJSON *mac_item = cJSON_GetObjectItem(params, "mac");
        cJSON *name_item = cJSON_GetObjectItem(params, "name");
        cJSON *drum_type_down_item = cJSON_GetObjectItem(params, "drum_type_down");
        cJSON *drum_type_up_item = cJSON_GetObjectItem(params, "drum_type_up");
        cJSON *drum_type_horiz_item = cJSON_GetObjectItem(params, "drum_type_horiz");

        if (!mac_item || !name_item ||
            !cJSON_IsString(mac_item) || !cJSON_IsString(name_item)) {
            result = create_response(cmd, seq, "error", NULL, "invalid_params", response, response_max_len);
        } else if (g_config.device_count >= MAX_DEVICES) {
            result = create_response(cmd, seq, "error", NULL, "device_limit_reached", response, response_max_len);
        } else {
            // 添加新设备
            int new_id = g_config.device_count + 1;
            device_config_t *device = &g_config.devices[g_config.device_count];
            device->device_id = new_id;
            strncpy(device->name, name_item->valuestring, sizeof(device->name) - 1);
            strncpy(device->mac, mac_item->valuestring, sizeof(device->mac) - 1);
            device->drum_type_down = (drum_type_down_item && cJSON_IsNumber(drum_type_down_item)) ? drum_type_down_item->valueint : 0;
            device->drum_type_up = (drum_type_up_item && cJSON_IsNumber(drum_type_up_item)) ? drum_type_up_item->valueint : 1;
            device->drum_type_horiz = (drum_type_horiz_item && cJSON_IsNumber(drum_type_horiz_item)) ? drum_type_horiz_item->valueint : 2;
            device->sensitivity = 75; // 默认灵敏度
            g_config.device_count++;

            config_save(&g_config);

            cJSON *data = cJSON_CreateObject();
            cJSON_AddNumberToObject(data, "device_id", new_id);
            result = create_response(cmd, seq, "ok", data, NULL, response, response_max_len);
        }
    } else if (strcmp(cmd, "remove_device") == 0) {
        cJSON *device_id_item = cJSON_GetObjectItem(params, "device_id");

        if (!device_id_item || !cJSON_IsNumber(device_id_item)) {
            result = create_response(cmd, seq, "error", NULL, "invalid_params", response, response_max_len);
        } else {
            int device_id = device_id_item->valueint;
            bool found = false;

            // 查找并移除设备
            for (int i = 0; i < g_config.device_count; i++) {
                if (g_config.devices[i].device_id == device_id) {
                    // 将后面的设备前移
                    for (int j = i; j < g_config.device_count - 1; j++) {
                        g_config.devices[j] = g_config.devices[j + 1];
                    }
                    g_config.device_count--;
                    config_save(&g_config);
                    found = true;
                    break;
                }
            }

            if (found) {
                result = create_response(cmd, seq, "ok", NULL, NULL, response, response_max_len);
            } else {
                result = create_response(cmd, seq, "error", NULL, "device_not_found", response, response_max_len);
            }
        }
    } else {
        result = create_response(cmd, seq, "error", NULL, "invalid_command", response, response_max_len);
    }

    cJSON_Delete(root);
    return result;
}
