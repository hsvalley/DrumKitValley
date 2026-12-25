#include "i2s_output.h"
#include "esp_log.h"
#include "driver/i2s_std.h"
#include "freertos/FreeRTOS.h"

static const char *TAG = "I2S_OUTPUT";
static i2s_chan_handle_t tx_handle = NULL;

esp_err_t i2s_output_init(void)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 8;
    chan_cfg.dma_frame_num = 512;

    esp_err_t ret = i2s_new_channel(&chan_cfg, &tx_handle, NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create I2S channel");
        return ret;
    }

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(I2S_SAMPLE_RATE),
        // MS7126 为立体声 DAC：32bit 帧 / 24bit 位深（手册 6.1 节），BCLK = 64 × fs。
        // 【实测结论】必须用标准 Philips/I2S 格式：MSB 相对 WS 边沿延迟 1 个 BCLK。
        // 若改用 MSB（左对齐、无延迟）格式，DAC 会在晚 1 个 BCLK 处开始采样，
        // 把数据整体左移 1 位（幅度约 ×2）→ 超出 24bit 满量程，出现明显削顶失真。
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            // MCLK 由外部 12.288MHz 晶振提供，ESP32 不输出
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCK_PIN,
            .ws = I2S_LRC_PIN,
            .dout = I2S_DATA_PIN,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };

    ret = i2s_channel_init_std_mode(tx_handle, &std_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init I2S std mode");
        return ret;
    }

    ret = i2s_channel_enable(tx_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to enable I2S channel");
        return ret;
    }

    ESP_LOGI(TAG, "I2S initialized, sample rate: %d Hz", I2S_SAMPLE_RATE);
    return ESP_OK;
}

esp_err_t i2s_output_write(const int32_t *data, size_t samples, size_t *bytes_written)
{
    size_t bytes_to_write = samples * sizeof(int32_t);
    return i2s_channel_write(tx_handle, data, bytes_to_write, bytes_written, portMAX_DELAY);
}

esp_err_t i2s_output_deinit(void)
{
    if (tx_handle) {
        i2s_channel_disable(tx_handle);
        i2s_del_channel(tx_handle);
        tx_handle = NULL;
    }
    return ESP_OK;
}
