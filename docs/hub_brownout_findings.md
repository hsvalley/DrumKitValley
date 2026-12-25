# 中心设备（Hub）调试记录：掉电重启 + MS7126 无声

> 状态：**已解决** —— 在 `VCC3V3` 上并 220µF 后，板子恢复正常启动。
> 板子：ESP32-S3 中心设备 V1.1（20260617 原理图）

## 0. 验证结果

加装 220µF 后：开机重启数次 → 随后稳定，成功运行到 `System running`。

日志证据：

- 最后一次掉电复位为 `rst:0x3 (RTC_SW_SYS_RST)`，`Saved PC` 指向
  `rtc_brownout_isr_handler`（`power_supply/brownout.c:82`）。因
  `CONFIG_ESP_BROWNOUT_USE_INTR=y`，BOD 中断先打日志再主动软复位 —— 机制确认。
- 成功那次出现
  `phy_init: Saving new calibration data due to checksum failure or outdated calibration data, mode(0)`
  —— **全量校准首次完整跑完并存入 `phy_init` 分区**，此后每次只做部分校准、
  负载显著降低。这正是"重启几次后自己就好了"的原因，也印证了第 2 节的自锁循环。

⚠️ `idf.py erase-flash` 或擦除 NVS / `phy_init` 分区会丢掉校准数据，
**头几次开机可能再次掉电重启**，等它重新存好即恢复，不是故障复发。

### R11 的处理决定：暂不改（保持 1K，充电 ~1.2A）

理由：配 5V/2A 适配器充电时电流充足、充得快。

要注意代价 —— TP4056 的充电电流是**恒流**的（电池未接近满电时一律按设定值索取），
所以在 **PC USB 2.0 口（500mA）** 上：

- 端口被过度索取、电压塌陷 → 充电反而变慢或断续；
- 若 `S5` 在 USB 档，系统会跟着受影响；串口链路（`CH343P` 取自 VBUS）也可能不稳。

**结论：用 PC 口调试时让电池保持满电（此时进入 CV/停机，索取很小）；充电请用适配器。**

## 1. 现象

上电后固件跑完 `I2S_OUTPUT` / `MS7126` 初始化，在 WiFi PHY 初始化处反复复位：

```
I (1843) phy_init: phy_version 711,97bcf0a2,Aug 25 2025,19:04:10
E BOD: Brownout detector was triggered          <-- 或日志被从中间截断
ESP-ROM:esp32s3-20210327
rst:0x1 (POWERON),boot:0x29 (SPI_FAST_FLASH_BOOT)
```

`S5` 电源选择开关拨到电池档或 USB 档都一样重启。
另有旁证：每次复位的 `boot:` 值都不同（`0x28` / `0x2b` / `0x29`），说明复位瞬间采样到的 strapping 电平随电源漂移。

## 2. 结论：两个相互独立的问题，都要修

### 问题 A（输入侧）：充电电流 1.2A，而 PC 端口只有 500mA

- `U5 = TP4056`，`PROG`（pin 2）旁的电阻为 **`R11 = 1K-5%`**。
- TP4056：`I_BAT = 1200 / R_PROG(Ω)` → **I_BAT ≈ 1.2A**。
- PC 的 USB 2.0 口上限 500mA，超了 2.4 倍 → VBUS 被拖垮。
- 后果：
  - `S5` 拨 USB 档时系统吃的就是这条被拖垮的 5V → 必然 brownout；
  - `CH343P`（USB 串口）大概率也取自 VBUS → 串口链路不稳，日志被截断；
  - TP4056 的 `VCC` 取自 USB 侧，与 `S5` 无关，所以**两个档位下 PC 口都被过度索取**。

### 问题 B（输出侧）：3V3 没有任何储能电容

整板电容统计（≥1µF）：

| 容值 | 数量 |
|---|---|
| 10µF | 8 |
| 2.2µF | 2 |
| 1µF | 3 |

**没有任何一颗大于 10µF。** buck 输出侧只有 `C51 10µF + C52 100nF`。

推算（与实测吻合）：

```
ΔV = I · Δt / C
0.86V = 0.35A × Δt / 10µF   →   Δt ≈ 29µs
```

即 WiFi RF 校准那一刻的电流阶跃，只要 buck 环路响应需要约 29µs，输出就掉 ≥0.86V
（3.30V → 跌破 BOD 阈值 2.44V）。这正是"两个档位都重启"的原因 —— 瓶颈在 buck
输出侧，与输入来自哪里无关。

## 3. 供电拓扑（从原理图导线与网络标号解析）

```
Type-C VBUS ──► D1 SS24 ──► VBUSB ─┬──► U5 TP4056 VCC（充电输入，与 S5 无关）
                                    └──► S5 pin3
锂电池 ◄─ U9 DW01 + U8 8205A 保护 ◄── B+ ─┬─► TP4056 BAT
                                          └─► S5 pin1
                     S5 pin2 = VCC5V（公共端）──► U39 LC2202 buck ──► VCC3V3
U39 = LC2202：L4 2.2uH-2.8A，反馈 R94 680K / R93 150K，FB=0.6V → 输出 3.32V
整板只有 L4 一颗电感 ⇒ 没有升压电路，电池 3.0–4.2V 不会变成 5V
```

## 4. 待做的两处硬件改动

### ① `R11`：1K → 10K（充电电流 1.2A → ~120mA）

使 PC USB 2.0 口能同时供充电与系统：`120mA + ~350mA(系统峰值) ≈ 470mA < 500mA`。
副作用：充电变慢（1000mAh 约 8–10 小时）。

> ⚠️ R11 是按"PROG 引脚侧唯一一颗电阻"的位置推断的，改前请在原理图上核对位号。

### ② `VCC3V3` 上并储能电容（16V 低 ESR 电解/钽，注意极性）

尽量贴近 ESP32 模组的 3V3 引脚，与现有 `C51 10µF` / `C52 100nF` 并联。
470µF 时同样阶跃只掉约 0.02V。

**实际采用：中心设备（ESP32-S3）220µF，端点设备（ESP32-C3）100µF。
两台设备加装后均恢复正常启动，问题确认解决。**

建议同时在 `VCC5V` / `VBUSB` 输入侧也并 470–1000µF。

## 5. 软件侧临时验证（无需焊接）

```
idf.py menuconfig
→ Component config → PHY → RF calibration → No calibration
   (CONFIG_ESP_PHY_RF_CAL_NONE=y)
```

去掉电流阶跃。配合"适配器充满电池 + `S5` 拨电池档 + PC 插着看日志"，
是最有希望跑起来的组合。若能到 `System running`，即同时确认 A、B 两个问题。
代价：RF 不做校准，性能下降，仅作验证与临时可用。

补充数据（ESP32-S3 的 BOD 档位，来自 IDF v5.5.2 源码
`esp_hw_support/power_supply/port/esp32s3/Kconfig.power`，注意与其它目标芯片方向相反）：

| SEL | 触发电压 |
|---|---|
| 7（S3 默认，当前配置） | **2.44V（最低档）** |
| 6 | 2.56V |
| 5 | 2.67V |
| 4 | 2.84V |
| 3 | 2.98V |
| 2 | 3.19V |
| 1 | 3.30V |

**已经在最低阈值，没有软件后门可降。**

## 6. 供电策略建议

- **调试**：PC USB + `S5` 电池档 + 电池充满（改完 R11 后 USB 档也可用）。
- **演奏**：5V/2A 适配器。
- 不要再让 PC 的 500mA 口同时承担 1.2A 充电 + ESP32 + MS7126。

## 7. MS7126 无声问题（已解决）—— 问题 C

电源修好后板子能正常启动、ESP-NOW 正常，`Trigger:` 日志也确认固件在送有效音频
（`samples=47787 vel=64` → 混音增益约 0.40），但**完全无声**。

**根因（芯片原厂确认）**：MS7126 的"免配置"模式（`MODE`=1）有一个硬件要求 ——
**`IIC_SCL`(pin20) 必须保持低电平**。而本板 SCL 经 10K 上拉到 3V3（`R247`/`R248`），
SCL 恒为高 → 免配置模式不成立 → 芯片不出声。

注意：`MODE=1` 时 I²C 本来就不通（设计如此），所以"I²C 扫描不到器件"是**正常现象**，
不能据此推断芯片没在运行 —— 这两件事必须分开判断。

**解决**（`main.c` 的 `app_main()` 开头，`MS7126_USE_I2C 0` 时生效）：

```
① GPIO41 (IIC_SCL) 拉低
② GPIO40 (RSTN = 模块 pin33) 拉低 10ms → 拉高 → 等 100ms
③ 之后 SCL 保持低电平
```

上电到 `app_main` 之间约 690ms 内 SCL 是高，靠第 ② 步的 RSTN 复位让芯片带着
SCL=0 **重新采样**来纠正，因此无需改硬件。

**下一版硬件建议**：SCL 直接接地（即手册 10.3/10.4 参考图里"IIC 拉死"的接法），
不再依赖固件拉低 + 复位补救。

## 8. 其余仍待确认的事项

1. **I²S 数据对齐 —— 已确定：必须用标准 Philips / I2S 格式**。
   最初按手册 6.1 时序图（PDF 文字提取后只剩"1…32"，被误读为"无延迟/左对齐"）改成了
   `I2S_STD_MSB_SLOT_DEFAULT_CONFIG`，结果**出现明显削顶失真**：
   DAC 在晚 1 个 BCLK 处采样，把数据整体左移 1 位（幅度约 ×2）。
   正常路径下 `S<<16` 取高 24 位 = `S<<8`，峰值 32767×256 = 8320000 < 8388607（满量程），
   本不该削顶；削顶即证明幅度被翻倍。已改回 `I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG`。
   **教训：时序图不能靠 PDF 文字提取来判读。**
2. **端点设备（ESP32-C3）**：`sdkconfig` 里 flash 为 2MB，但原理图型号为
   `ESP32-C3FH4`（4MB），`sdkconfig.defaults` 里也没有该配置项 → 待确认后修正。
3. **`partitions.csv`**：`factory` 仍为 3M，image 已约 2.43MB（约 81%）。中心设备
   flash 已改为 16MB，可安全把 `factory` 扩到 4M（只改大小、不动 nvs/phy_init 偏移）。
4. `Trigger:` 诊断日志（每次敲击一行）在确认无问题后可降级为 `ESP_LOGD` 或删除。

## 9. 本轮已改动的文件

| 文件 | 改动 |
|---|---|
| `firmware/hub/main/main.c` | **免配置时序**：`app_main()` 开头先拉低 `IIC_SCL`(GPIO41)，再用 `RSTN`(GPIO40) 复位 MS7126；`MS7126_USE_I2C 0`；`POWER_GPIO` 12→35（GPIO12 原理图上未连接）；新增 `MS7126_HOLD_IN_RESET` 诊断开关；新增 `Trigger:` 诊断日志 |
| `firmware/hub/main/i2s_output.c` | I²S 槽位 Philips → MSB |
| `firmware/hub/sdkconfig.defaults` / `sdkconfig` | flash 4MB → 16MB |
| `tools/audio_converter.py` | 输出改 UTF-8；非 16-bit 输入改为硬错误 |
| `tools/convert_all_samples.sh` | 补上 ffmpeg 归一化到 16bit/48kHz/单声道 |
| `assets/generated/*/*_drum.h` | 18 个文件重新生成为 UTF-8（数值不变） |
