# 音频资源目录

## 目录结构

```
assets/
├── samples/              # 音频样本文件
│   ├── rock/            # Rock音色组
│   │   ├── kick.wav
│   │   ├── snare.wav
│   │   ├── openhat.wav
│   │   ├── hihat.wav
│   │   ├── tom.wav
│   │   └── crash.wav
│   ├── jazz/            # Jazz音色组
│   │   ├── kick.wav
│   │   ├── snare.wav
│   │   ├── openhat.wav
│   │   ├── hihat.wav
│   │   ├── tom.wav
│   │   └── crash.wav
│   └── electronic/      # Electronic音色组
│       ├── kick.wav
│       ├── snare.wav
│       ├── openhat.wav
│       ├── hihat.wav
│       ├── tom.wav
│       └── crash.wav
└── generated/           # 转换后的C头文件（自动生成）
    ├── rock/
    ├── jazz/
    └── electronic/
```

## 音频文件要求

### 格式规范
- **文件格式**: WAV (PCM)
- **采样率**: 44100 Hz
- **位深**: 16-bit
- **声道**: 单声道（推荐）或立体声（会自动转换为单声道）
- **时长**: 建议0.5-2秒

### 文件命名
- `kick.wav` - 底鼓（Kick Drum）
- `snare.wav` - 军鼓（Snare Drum）
- `openhat.wav` - 开镲（Open Hi-Hat）
- `hihat.wav` - 闭镲（Hi-Hat）
- `tom.wav` - 通鼓（Tom）
- `crash.wav` - 吊镲（Crash Cymbal）

## 获取音频样本

### 方法1: 免费音频库
推荐的免费鼓音样本网站：
- [Freesound.org](https://freesound.org/) - 搜索 "drum samples"
- [99Sounds](https://99sounds.org/) - 免费鼓音色包
- [Bedroom Producers Blog](https://bedroomproducersblog.com/) - 免费样本
- [Splice](https://splice.com/sounds/free) - 部分免费样本

### 方法2: 录制真实鼓声
使用麦克风录制真实架子鼓：
1. 使用Audacity等录音软件
2. 录制每个鼓的单次击打
3. 导出为WAV格式（44.1kHz, 16-bit）

### 方法3: 使用鼓机软件
使用软件生成鼓声：
- Hydrogen Drum Machine
- DrumGizmo
- MT Power Drum Kit

## 转换音频为C数组

### 批量转换脚本

将WAV文件放入对应的音色组目录后，运行转换脚本：

```bash
cd tools

# 转换Rock音色组
python audio_converter.py ../assets/samples/rock/kick.wav ../assets/generated/rock/kick_drum.h rock_kick
python audio_converter.py ../assets/samples/rock/snare.wav ../assets/generated/rock/snare_drum.h rock_snare
python audio_converter.py ../assets/samples/rock/openhat.wav ../assets/generated/rock/openhat_drum.h rock_openhat
python audio_converter.py ../assets/samples/rock/hihat.wav ../assets/generated/rock/hihat_drum.h rock_hihat
python audio_converter.py ../assets/samples/rock/tom.wav ../assets/generated/rock/tom_drum.h rock_tom
python audio_converter.py ../assets/samples/rock/crash.wav ../assets/generated/rock/crash_drum.h rock_crash

# 转换Jazz音色组
python audio_converter.py ../assets/samples/jazz/kick.wav ../assets/generated/jazz/kick_drum.h jazz_kick
python audio_converter.py ../assets/samples/jazz/snare.wav ../assets/generated/jazz/snare_drum.h jazz_snare
python audio_converter.py ../assets/samples/jazz/openhat.wav ../assets/generated/jazz/openhat_drum.h jazz_openhat
python audio_converter.py ../assets/samples/jazz/hihat.wav ../assets/generated/jazz/hihat_drum.h jazz_hihat
python audio_converter.py ../assets/samples/jazz/tom.wav ../assets/generated/jazz/tom_drum.h jazz_tom
python audio_converter.py ../assets/samples/jazz/crash.wav ../assets/generated/jazz/crash_drum.h jazz_crash

# 转换Electronic音色组
python audio_converter.py ../assets/samples/electronic/kick.wav ../assets/generated/electronic/kick_drum.h electronic_kick
python audio_converter.py ../assets/samples/electronic/snare.wav ../assets/generated/electronic/snare_drum.h electronic_snare
python audio_converter.py ../assets/samples/electronic/openhat.wav ../assets/generated/electronic/openhat_drum.h electronic_openhat
python audio_converter.py ../assets/samples/electronic/hihat.wav ../assets/generated/electronic/hihat_drum.h electronic_hihat
python audio_converter.py ../assets/samples/electronic/tom.wav ../assets/generated/electronic/tom_drum.h electronic_tom
python audio_converter.py ../assets/samples/electronic/crash.wav ../assets/generated/electronic/crash_drum.h electronic_crash
```

### 自动化转换脚本

创建 `tools/convert_all_samples.sh`:

```bash
#!/bin/bash
# 批量转换所有音频样本

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ASSETS_DIR="$SCRIPT_DIR/../assets"

# 创建输出目录
mkdir -p "$ASSETS_DIR/generated/rock"
mkdir -p "$ASSETS_DIR/generated/jazz"
mkdir -p "$ASSETS_DIR/generated/electronic"

# 转换函数
convert_preset() {
    local preset=$1
    echo "转换 $preset 音色组..."

    for drum in kick snare openhat hihat tom crash; do
        input="$ASSETS_DIR/samples/$preset/$drum.wav"
        output="$ASSETS_DIR/generated/$preset/${drum}_drum.h"
        array_name="${preset}_${drum}"

        if [ -f "$input" ]; then
            echo "  转换 $drum.wav..."
            python "$SCRIPT_DIR/audio_converter.py" "$input" "$output" "$array_name"
        else
            echo "  警告: $input 不存在，跳过"
        fi
    done
}

# 转换所有音色组
convert_preset "rock"
convert_preset "jazz"
convert_preset "electronic"

echo ""
echo "转换完成！生成的头文件位于: $ASSETS_DIR/generated/"
echo "请将这些头文件包含到 firmware/hub/main/sound_bank.c 中"
```

## 更新固件代码

转换完成后，编辑 `firmware/hub/main/sound_bank.c`：

```c
#include "sound_bank.h"
#include <stddef.h>

// 包含生成的头文件
#include "../../../assets/generated/rock/kick_drum.h"
#include "../../../assets/generated/rock/snare_drum.h"
#include "../../../assets/generated/rock/openhat_drum.h"
#include "../../../assets/generated/rock/hihat_drum.h"
#include "../../../assets/generated/rock/tom_drum.h"
#include "../../../assets/generated/rock/crash_drum.h"

#include "../../../assets/generated/jazz/kick_drum.h"
#include "../../../assets/generated/jazz/snare_drum.h"
#include "../../../assets/generated/jazz/openhat_drum.h"
#include "../../../assets/generated/jazz/hihat_drum.h"
#include "../../../assets/generated/jazz/tom_drum.h"
#include "../../../assets/generated/jazz/crash_drum.h"

#include "../../../assets/generated/electronic/kick_drum.h"
#include "../../../assets/generated/electronic/snare_drum.h"
#include "../../../assets/generated/electronic/openhat_drum.h"
#include "../../../assets/generated/electronic/hihat_drum.h"
#include "../../../assets/generated/electronic/tom_drum.h"
#include "../../../assets/generated/electronic/crash_drum.h"

// 音色预设数组
static const sound_preset_t presets[] = {
    // Rock预设
    {
        .name = "Rock",
        .kick_data = rock_kick_data,
        .kick_length = rock_kick_length,
        .snare_data = rock_snare_data,
        .snare_length = rock_snare_length,
        .openhat_data = rock_openhat_data,
        .openhat_length = rock_openhat_length,
        .hihat_data = rock_hihat_data,
        .hihat_length = rock_hihat_length,
        .tom_data = rock_tom_data,
        .tom_length = rock_tom_length,
        .crash_data = rock_crash_data,
        .crash_length = rock_crash_length,
    },
    // Jazz预设
    {
        .name = "Jazz",
        .kick_data = jazz_kick_data,
        .kick_length = jazz_kick_length,
        .snare_data = jazz_snare_data,
        .snare_length = jazz_snare_length,
        .openhat_data = jazz_openhat_data,
        .openhat_length = jazz_openhat_length,
        .hihat_data = jazz_hihat_data,
        .hihat_length = jazz_hihat_length,
        .tom_data = jazz_tom_data,
        .tom_length = jazz_tom_length,
        .crash_data = jazz_crash_data,
        .crash_length = jazz_crash_length,
    },
    // Electronic预设
    {
        .name = "Electronic",
        .kick_data = electronic_kick_data,
        .kick_length = electronic_kick_length,
        .snare_data = electronic_snare_data,
        .snare_length = electronic_snare_length,
        .openhat_data = electronic_openhat_data,
        .openhat_length = electronic_openhat_length,
        .hihat_data = electronic_hihat_data,
        .hihat_length = electronic_hihat_length,
        .tom_data = electronic_tom_data,
        .tom_length = electronic_tom_length,
        .crash_data = electronic_crash_data,
        .crash_length = electronic_crash_length,
    }
};

// ... 其余代码保持不变
```

## 音频文件大小估算

### 内存占用计算
- 采样率: 44100 Hz
- 位深: 16-bit (2字节)
- 时长: 1秒

**单个样本大小** = 44100 × 2 = 88,200 字节 ≈ 86 KB

**完整音色组** (6个鼓) ≈ 516 KB

**3个音色组总计** ≈ 1 MB

### 优化建议
如果内存不足，可以：
1. 缩短样本时长（0.5秒）
2. 降低采样率（22050 Hz）
3. 只保留1-2个音色组
4. 使用外部Flash存储

## 注意事项

1. **版权**: 确保使用的音频样本有合法使用权限
2. **文件大小**: ESP32-S3有足够的Flash空间，但注意总大小不要超过分区限制
3. **音质**: 建议使用高质量的音频源，避免失真和噪音
4. **音量**: 确保各个样本音量相对平衡
5. **格式**: 严格按照44.1kHz 16-bit格式，否则可能导致播放异常

## 快速开始示例

如果你想快速测试，可以：

1. 从Freesound.org下载6个鼓声样本
2. 使用Audacity转换为正确格式
3. 放入 `assets/samples/rock/` 目录
4. 运行转换脚本
5. 更新sound_bank.c
6. 重新编译固件

## 故障排除

### 问题: 转换后的文件太大
**解决**: 缩短音频时长或降低采样率

### 问题: 播放有杂音
**解决**: 检查WAV文件格式是否正确（44.1kHz, 16-bit, PCM）

### 问题: 编译时内存不足
**解决**: 减少音色组数量或使用外部Flash

## 相关文档

- [音频转换工具使用说明](../tools/audio_converter.py)
- [固件开发指南](../docs/development.md)
- [项目架构文档](../docs/architecture.md)
