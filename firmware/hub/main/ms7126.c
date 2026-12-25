#include "ms7126.h"
#include "esp_log.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MS7126";

static i2c_master_bus_handle_t s_bus_handle = NULL;
static i2c_master_dev_handle_t s_dev_handle = NULL;

/*
 * MS7126 寄存器映射（参考 MS7126_registers.txt / 数据手册 6.3 节）
 * -------------------------------------------------------------------------
 *  0x00 LCAVC  左声道模拟音量（AVOLL[4:0]，0x00=最大音量 ~ 0x1F=模拟静音）
 *  0x01 RCAVC  右声道模拟音量（AVOLR[4:0]）
 *  0x03 MUTE   静音/预充电控制（DMUTEL[7]、DMUTER[6]、PCHGL[5]、PCHGR[4]）
 *  0x05 DACPDC 模拟模块 DAC 断电控制（PDBIAS[5]/PDCHG[4]/PWDNL[3]/PWDNR[2]/PDPAL[1]/PDPAR[0]）
 *  0x07 DACC   DAC 控制（DACEN[0] 使能；DAC 立体声/单声道模式[2:1]）
 *  0x08 IISC   IIS 接口控制（SRESET[1] 软复位）
 *  0x09 LCDVC  左声道数字音量（默认 0x80 = 0dB，保持默认）
 *  0x0A RCDVC  右声道数字音量（默认 0x80 = 0dB，保持默认）
 * -------------------------------------------------------------------------
 *  注意：0x02 / 0x04 / 0x06 为保留寄存器，请勿更改默认值。
 */
#define MS7126_REG_LVOL    0x00
#define MS7126_REG_RVOL    0x01
#define MS7126_REG_MUTE    0x03
#define MS7126_REG_DACPDC  0x05
#define MS7126_REG_DACC    0x07
#define MS7126_REG_IISC    0x08

// MUTE(0x03)：DMUTEL/DMUTER=1 静音，低 4 位保留位与复位值(0x05)保持一致
#define MS7126_MUTE_ON     0xC5   // 0b11_00_0101：左右声道数字模块静音
#define MS7126_MUTE_OFF    0x05   // 0b00_00_0101：解除静音（= 复位值）

/*
 * MS7126 采用「寄存器地址 + 数据」双字节写协议（数据手册 6.2 节）：
 *   START -> 7bit 地址(0x40)+R/W=0 -> ACK -> 8bit 寄存器地址 -> ACK
 *         -> 8bit 数据 -> ACK -> STOP
 */
static esp_err_t ms7126_write_reg(uint8_t reg, uint8_t val)
{
    if (s_dev_handle == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t data[2] = { reg, val };
    return i2c_master_transmit(s_dev_handle, data, sizeof(data), 100);
}

// 带日志的寄存器写，便于定位是哪一步 NACK
static esp_err_t ms7126_write_reg_checked(const char *step, uint8_t reg, uint8_t val)
{
    esp_err_t ret = ms7126_write_reg(reg, val);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "%s: write reg 0x%02X = 0x%02X failed: %s",
                 step, reg, val, esp_err_to_name(ret));
    }
    return ret;
}

// 扫描 I2C 总线；返回是否探测到 MS7126（7-bit 0x40 = 8-bit 写 0x80）
static bool ms7126_scan_bus(void)
{
    bool found_target = false;
    ESP_LOGI(TAG, "Scanning I2C bus (7-bit addr / 8-bit write)...");
    for (uint16_t addr = 0x03; addr <= 0x7F; addr++) {
        if (i2c_master_probe(s_bus_handle, addr, 20) == ESP_OK) {
            ESP_LOGI(TAG, "  I2C device found: 7-bit 0x%02X = 8-bit write 0x%02X",
                     addr, (unsigned)(addr << 1));
            if (addr == MS7126_I2C_ADDR) {
                found_target = true;
            }
        }
    }
    if (!found_target) {
        ESP_LOGW(TAG, "MS7126 not found at 7-bit 0x%02X (8-bit write 0x%02X)",
                 MS7126_I2C_ADDR, (unsigned)(MS7126_I2C_ADDR << 1));
    }
    return found_target;
}

/*
 * 诊断：在 I2C / RSTN 被驱动接管之前，把三个引脚临时配成浮空输入，
 * 读取其原始电平，用于定位硬件问题：
 *   - SDA/SCL 空闲应为高电平（有上拉）；读到的若是 0，说明没有上拉或被短路/拉死。
 *   - RSTN 复位释放后应为高电平。
 */
static void ms7126_pin_diagnostic(void)
{
    gpio_config_t diag = {
        .pin_bit_mask = (1ULL << MS7126_I2C_SDA_PIN) |
                        (1ULL << MS7126_I2C_SCL_PIN) |
                        (1ULL << MS7126_RSTN_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    if (gpio_config(&diag) != ESP_OK) {
        ESP_LOGW(TAG, "Pin diagnostic gpio_config failed");
        return;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
    ESP_LOGI(TAG, "Pin diag: SDA(GPIO%d)=%d SCL(GPIO%d)=%d RSTN(GPIO%d)=%d",
             MS7126_I2C_SDA_PIN, gpio_get_level(MS7126_I2C_SDA_PIN),
             MS7126_I2C_SCL_PIN, gpio_get_level(MS7126_I2C_SCL_PIN),
             MS7126_RSTN_PIN, gpio_get_level(MS7126_RSTN_PIN));
}

static esp_err_t ms7126_reset(void)
{
    // RSTN 低有效：拉低 10ms 复位，再拉高释放；随后等待芯片数字内核与外部 MCLK 晶振稳定
    esp_err_t ret = gpio_set_level(MS7126_RSTN_PIN, 0);
    if (ret != ESP_OK) {
        return ret;
    }
    vTaskDelay(pdMS_TO_TICKS(10));

    ret = gpio_set_level(MS7126_RSTN_PIN, 1);
    if (ret != ESP_OK) {
        return ret;
    }
    vTaskDelay(pdMS_TO_TICKS(100));

    return ESP_OK;
}

// 释放当前 I2C 总线资源（供重新初始化前调用）
static void ms7126_release_bus(void)
{
    if (s_dev_handle) {
        i2c_master_bus_rm_device(s_dev_handle);
        s_dev_handle = NULL;
    }
    if (s_bus_handle) {
        i2c_del_master_bus(s_bus_handle);
        s_bus_handle = NULL;
    }
}

// 用指定 SDA/SCL 初始化 I2C 并扫描，返回是否找到 MS7126(0x40)
static bool ms7126_init_bus_and_scan(int sda, int scl)
{
    ms7126_release_bus();

    i2c_master_bus_config_t bus_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = scl,
        .sda_io_num = sda,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    if (i2c_new_master_bus(&bus_cfg, &s_bus_handle) != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus init failed (SDA=%d SCL=%d)", sda, scl);
        return false;
    }

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MS7126_I2C_ADDR,
        .scl_speed_hz = 100000,
    };
    if (i2c_master_bus_add_device(s_bus_handle, &dev_cfg, &s_dev_handle) != ESP_OK) {
        ESP_LOGE(TAG, "I2C device add failed (SDA=%d SCL=%d)", sda, scl);
        return false;
    }

    ESP_LOGI(TAG, "I2C bus ready: SDA=GPIO%d SCL=GPIO%d", sda, scl);
    return ms7126_scan_bus();
}

/*
 * 数据手册 6.4 节上电配置序列（步骤 1~5，保持静音）。
 * 步骤 6（解除静音）延后到 ms7126_set_mute(false) 执行，避免 RF 校准期间产生杂音。
 */
static esp_err_t ms7126_apply_init_sequence(void)
{
    esp_err_t ret;

    // 步骤 1：配置 IIS 从机模式，使能数字模块
    if ((ret = ms7126_write_reg_checked("step1-IISC", MS7126_REG_IISC, 0x03)) != ESP_OK) return ret;
    if ((ret = ms7126_write_reg_checked("step1-DACC", MS7126_REG_DACC, 0x01)) != ESP_OK) return ret;

    // 步骤 2：静音（模拟音量置最大衰减，进一步抑制上电爆音）
    if ((ret = ms7126_write_reg_checked("step2-MUTE", MS7126_REG_MUTE, MS7126_MUTE_ON)) != ESP_OK) return ret;
    if ((ret = ms7126_write_reg_checked("step2-LVOL", MS7126_REG_LVOL, 0x1F)) != ESP_OK) return ret;
    if ((ret = ms7126_write_reg_checked("step2-RVOL", MS7126_REG_RVOL, 0x1F)) != ESP_OK) return ret;

    // 步骤 3：打开预充电电容（偏置/电荷泵上电，DAC 通道与耳机功放仍关闭）
    if ((ret = ms7126_write_reg_checked("step3-DACPDC", MS7126_REG_DACPDC, 0xCF)) != ESP_OK) return ret;
    if ((ret = ms7126_write_reg_checked("step3-MUTE", MS7126_REG_MUTE, 0xF5)) != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(600));   // 延时 500ms ~ 1s，等待预充电电容充电

    // 步骤 4：关闭预充电，启用左右 DAC 通道
    if ((ret = ms7126_write_reg_checked("step4-DACPDC", MS7126_REG_DACPDC, 0xD3)) != ESP_OK) return ret;
    if ((ret = ms7126_write_reg_checked("step4-MUTE", MS7126_REG_MUTE, MS7126_MUTE_ON)) != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(1));     // 延时 >=500us

    // 步骤 5：使能（耳机功放 L/R 上电，此时仍保持静音）
    if ((ret = ms7126_write_reg_checked("step5-DACPDC", MS7126_REG_DACPDC, 0xD0)) != ESP_OK) return ret;

    return ESP_OK;
}

esp_err_t ms7126_init(void)
{
    esp_err_t ret;

    // 0. 引脚原始电平诊断（在引脚被驱动接管之前）
    ms7126_pin_diagnostic();

    // 1. RSTN 引脚配置为输出，并先保持复位（拉低）
    gpio_config_t rst_cfg = {
        .pin_bit_mask = 1ULL << MS7126_RSTN_PIN,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ret = gpio_config(&rst_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "RSTN GPIO config failed");
        return ret;
    }
    gpio_set_level(MS7126_RSTN_PIN, 0);

    // 2. 释放复位（RSTN 拉高），等待芯片与外部 MCLK 晶振稳定
    ret = ms7126_reset();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Reset failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 3. 初始化 I2C 并扫描；失败则对调 SDA/SCL 再试（容忍接反）
    bool found = ms7126_init_bus_and_scan(MS7126_I2C_SDA_PIN, MS7126_I2C_SCL_PIN);
    if (!found) {
        ESP_LOGW(TAG, "Not found on default order, trying swapped SDA/SCL ...");
        found = ms7126_init_bus_and_scan(MS7126_I2C_SCL_PIN, MS7126_I2C_SDA_PIN);
    }
    if (!found) {
        ESP_LOGE(TAG, "MS7126 not found on either SDA/SCL order - check power, pull-up, MCLK");
        return ESP_ERR_NOT_FOUND;
    }

    // 4. 写入上电初始化序列（带重试，容忍芯片上电较慢）
    ret = ms7126_apply_init_sequence();
    for (int attempt = 1; ret != ESP_OK && attempt < 3; attempt++) {
        ESP_LOGW(TAG, "Init sequence failed (%s), retrying %d/2...",
                 esp_err_to_name(ret), attempt);
        vTaskDelay(pdMS_TO_TICKS(200));
        ret = ms7126_apply_init_sequence();
    }
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "MS7126 init sequence failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "MS7126 initialized (muted)");
    return ESP_OK;
}

esp_err_t ms7126_set_mute(bool mute)
{
    esp_err_t ret;

    if (mute) {
        ret = ms7126_write_reg(MS7126_REG_MUTE, MS7126_MUTE_ON);
    } else {
        // 数据手册 6.4 步骤 6：模拟音量回 0dB 并解除静音
        ret = ms7126_write_reg(MS7126_REG_LVOL, 0x00);
        if (ret == ESP_OK) {
            ret = ms7126_write_reg(MS7126_REG_RVOL, 0x00);
        }
        if (ret == ESP_OK) {
            ret = ms7126_write_reg(MS7126_REG_MUTE, MS7126_MUTE_OFF);
        }
    }

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Set mute=%d failed: %s", mute, esp_err_to_name(ret));
    }
    return ret;
}

esp_err_t ms7126_deinit(void)
{
    ms7126_release_bus();
    return ESP_OK;
}
