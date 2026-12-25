#include "protocol_handler.h"
#include "config_manager.h"
#include "audio_mixer.h"
#include "esp_log.h"
#include "cJSON.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

static const char *TAG = "PROTOCOL_HANDLER";

extern system_config_t g_config;
extern audio_mixer_t g_mixer;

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
    if (len >= max_len) {
        len = max_len - 1;
    }
    cJSON_free(json_str);
    cJSON_Delete(root);
    return len;
}

static void add_device_json(cJSON *array, const device_config_t *cfg)
{
    cJSON *device = cJSON_CreateObject();
    cJSON_AddStringToObject(device, "name", cfg->name);
    cJSON_AddStringToObject(device, "mac", cfg->mac);
    cJSON_AddNumberToObject(device, "drum_type", cfg->drum_type);
    cJSON_AddNumberToObject(device, "volume", cfg->volume);
    cJSON_AddNumberToObject(device, "sensitivity", cfg->sensitivity);
    cJSON_AddBoolToObject(device, "configured", cfg->configured);
    cJSON_AddNumberToObject(device, "battery", 100);
    cJSON_AddNumberToObject(device, "rssi", -50);
    cJSON_AddNumberToObject(device, "last_seen", 0);
    cJSON_AddItemToArray(array, device);
}

static device_config_t *find_device_by_mac(const char *mac)
{
    if (!mac) {
        return NULL;
    }

    for (int i = 0; i < g_config.device_count; i++) {
        if (strcasecmp(g_config.devices[i].mac, mac) == 0) {
            return &g_config.devices[i];
        }
    }
    return NULL;
}

static device_config_t *find_device_from_params(cJSON *params)
{
    if (!params) {
        return NULL;
    }

    cJSON *mac_item = cJSON_GetObjectItem(params, "mac");
    if (mac_item && cJSON_IsString(mac_item)) {
        return find_device_by_mac(mac_item->valuestring);
    }

    return NULL;
}

static uint8_t get_uint_param(cJSON *params, const char *name, uint8_t current,
                              uint8_t min_value, uint8_t max_value, bool *ok)
{
    if (!params) {
        return current;
    }

    cJSON *item = cJSON_GetObjectItem(params, name);
    if (!item) {
        return current;
    }
    if (!cJSON_IsNumber(item) || item->valueint < min_value || item->valueint > max_value) {
        *ok = false;
        return current;
    }
    return (uint8_t)item->valueint;
}

static int handle_get_devices(const char *cmd, int seq, char *response, int max_len)
{
    cJSON *data = cJSON_CreateObject();
    cJSON *devices = cJSON_CreateArray();
    for (int i = 0; i < g_config.device_count; i++) {
        add_device_json(devices, &g_config.devices[i]);
    }
    cJSON_AddItemToObject(data, "devices", devices);
    return create_response(cmd, seq, "ok", data, NULL, response, max_len);
}

static int handle_get_config(const char *cmd, int seq, char *response, int max_len)
{
    cJSON *data = cJSON_CreateObject();
    cJSON_AddNumberToObject(data, "volume", g_config.master_volume);
    cJSON_AddNumberToObject(data, "preset_id", g_config.preset_id);

    cJSON *devices = cJSON_CreateArray();
    for (int i = 0; i < g_config.device_count; i++) {
        add_device_json(devices, &g_config.devices[i]);
    }
    cJSON_AddItemToObject(data, "devices", devices);
    return create_response(cmd, seq, "ok", data, NULL, response, max_len);
}

static int handle_set_volume(cJSON *params, int seq, char *response, int max_len)
{
    bool ok = true;
    uint8_t volume = get_uint_param(params, "volume", g_config.master_volume, 0, 100, &ok);
    if (!ok) {
        return create_response("set_volume", seq, "error", NULL, "invalid_params", response, max_len);
    }

    g_config.master_volume = volume;
    audio_mixer_set_volume(&g_mixer, volume);
    config_save(&g_config);
    return create_response("set_volume", seq, "ok", NULL, NULL, response, max_len);
}

static int handle_set_sound_preset(cJSON *params, int seq, char *response, int max_len)
{
    bool ok = true;
    uint8_t preset_id = get_uint_param(params, "preset_id", g_config.preset_id, 0, 2, &ok);
    if (!ok) {
        return create_response("set_sound_preset", seq, "error", NULL, "invalid_params", response, max_len);
    }

    g_config.preset_id = preset_id;
    config_save(&g_config);
    return create_response("set_sound_preset", seq, "ok", NULL, NULL, response, max_len);
}

static int handle_set_device_config(cJSON *params, int seq, char *response, int max_len)
{
    if (!params) {
        return create_response("set_device_config", seq, "error", NULL, "invalid_params", response, max_len);
    }

    device_config_t *device = find_device_from_params(params);
    if (!device) {
        return create_response("set_device_config", seq, "error", NULL, "device_not_found", response, max_len);
    }

    bool ok = true;
    device->drum_type = get_uint_param(params, "drum_type", device->drum_type, 0, 5, &ok);
    device->volume = get_uint_param(params, "volume", device->volume, 0, 100, &ok);
    device->sensitivity = get_uint_param(params, "sensitivity", device->sensitivity, 0, 100, &ok);
    if (!ok) {
        return create_response("set_device_config", seq, "error", NULL, "invalid_params", response, max_len);
    }

    cJSON *name_item = cJSON_GetObjectItem(params, "name");
    if (name_item && cJSON_IsString(name_item)) {
        snprintf(device->name, sizeof(device->name), "%s", name_item->valuestring);
    }
    device->configured = true;
    config_save(&g_config);

    return create_response("set_device_config", seq, "ok", NULL, NULL, response, max_len);
}

static int handle_set_sensitivity(cJSON *params, int seq, char *response, int max_len)
{
    device_config_t *device = find_device_from_params(params);
    if (!device) {
        return create_response("set_sensitivity", seq, "error", NULL, "device_not_found", response, max_len);
    }

    bool ok = true;
    device->sensitivity = get_uint_param(params, "sensitivity", device->sensitivity, 0, 100, &ok);
    if (!ok) {
        return create_response("set_sensitivity", seq, "error", NULL, "invalid_params", response, max_len);
    }

    config_save(&g_config);
    return create_response("set_sensitivity", seq, "ok", NULL, NULL, response, max_len);
}

static int handle_remove_device(cJSON *params, int seq, char *response, int max_len)
{
    device_config_t *device = find_device_from_params(params);
    if (!device) {
        return create_response("remove_device", seq, "error", NULL, "device_not_found", response, max_len);
    }

    int index = device - g_config.devices;
    for (int i = index; i < g_config.device_count - 1; i++) {
        g_config.devices[i] = g_config.devices[i + 1];
    }
    g_config.device_count--;
    memset(&g_config.devices[g_config.device_count], 0,
           sizeof(g_config.devices[g_config.device_count]));
    if (config_save(&g_config) != ESP_OK) {
        return create_response("remove_device", seq, "error", NULL,
                               "save_failed", response, max_len);
    }
    return create_response("remove_device", seq, "ok", NULL, NULL, response, max_len);
}

int protocol_handler_process(const char *request, int request_len,
                             char *response, int response_max_len)
{
    cJSON *root = cJSON_Parse(request);
    if (!root) {
        ESP_LOGE(TAG, "Invalid app JSON (%d bytes): %.*s", request_len, request_len, request);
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
    int result;

    ESP_LOGI(TAG, "处理命令: %s, seq: %d", cmd, seq);

    ESP_LOGI(TAG, "App command received: cmd=%s, seq=%d", cmd, seq);
    if (params && cJSON_GetArraySize(params) > 0) {
        char *params_str = cJSON_PrintUnformatted(params);
        if (params_str) {
            ESP_LOGI(TAG, "App command params: %s", params_str);
            cJSON_free(params_str);
        }
    } else {
        ESP_LOGI(TAG, "App command params: none");
    }

    if (strcmp(cmd, "get_devices") == 0) {
        result = handle_get_devices(cmd, seq, response, response_max_len);
    } else if (strcmp(cmd, "get_config") == 0) {
        result = handle_get_config(cmd, seq, response, response_max_len);
    } else if (strcmp(cmd, "set_volume") == 0) {
        result = handle_set_volume(params, seq, response, response_max_len);
    } else if (strcmp(cmd, "set_sound_preset") == 0) {
        result = handle_set_sound_preset(params, seq, response, response_max_len);
    } else if (strcmp(cmd, "set_device_config") == 0) {
        result = handle_set_device_config(params, seq, response, response_max_len);
    } else if (strcmp(cmd, "set_sensitivity") == 0) {
        result = handle_set_sensitivity(params, seq, response, response_max_len);
    } else if (strcmp(cmd, "remove_device") == 0) {
        result = handle_remove_device(params, seq, response, response_max_len);
    } else {
        result = create_response(cmd, seq, "error", NULL, "invalid_command", response, response_max_len);
    }

    cJSON_Delete(root);
    return result;
}
