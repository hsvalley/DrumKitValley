# 免费鼓声样本获取指南

## 🎵 推荐的免费音频资源网站

### 1. Freesound.org ⭐ 推荐
**网址**: https://freesound.org/

**优点**:
- 最大的免费音频库
- 支持CC0和公共领域许可
- 高质量样本
- 可以预览和下载

**搜索关键词**:
- `kick drum one shot`
- `snare drum sample`
- `open hi-hat`
- `closed hi-hat`
- `tom drum sample`
- `crash cymbal`

**筛选条件**:
- License: CC0 (无版权限制)
- Format: WAV
- Channels: Mono (单声道)

**下载步骤**:
1. 注册免费账号
2. 搜索鼓声样本
3. 筛选CC0许可
4. 点击下载按钮
5. 选择WAV格式

### 2. 99Sounds
**网址**: https://99sounds.org/drum-samples/

**特点**:
- 免费鼓音色包
- 无需注册
- 直接下载

**推荐音色包**:
- "99 Free Drums" - 包含各种鼓声
- "Bedroom Drum Kit" - 适合Rock风格

### 3. Bedroom Producers Blog
**网址**: https://bedroomproducersblog.com/free-samples/

**特点**:
- 定期更新免费样本
- 多种风格
- 高质量

### 4. Splice (部分免费)
**网址**: https://splice.com/sounds/free

**特点**:
- 专业品质
- 部分免费样本
- 需要注册

### 5. Drum Samples (GitHub)
**网址**: https://github.com/search?q=drum+samples

**特点**:
- 开源项目
- 免费使用
- 可能需要格式转换

## 📥 快速下载方案

### 方案A: 手动下载（推荐）

**步骤**:

1. **访问 Freesound.org**
   ```
   https://freesound.org/search/?q=kick+drum&f=type:wav+license:"Creative+Commons+0"
   ```

2. **搜索并下载以下样本**:
   - Kick Drum (底鼓)
   - Snare Drum (军鼓)
   - Open Hi-Hat (开镲)
   - Closed Hi-Hat (闭镲)
   - Tom Drum (通鼓)
   - Crash Cymbal (吊镲)

3. **保存到项目目录**:
   ```
   assets/samples/rock/kick.wav
   assets/samples/rock/snare.wav
   assets/samples/rock/openhat.wav
   assets/samples/rock/hihat.wav
   assets/samples/rock/tom.wav
   assets/samples/rock/crash.wav
   ```

### 方案B: 使用现成的鼓音色包

**推荐音色包**:

1. **99 Free Drums**
   - 下载: https://99sounds.org/99-free-drums/
   - 包含: 99个鼓声样本
   - 许可: 免费使用

2. **Bedroom Drum Kit**
   - 搜索: "Bedroom Drum Kit free download"
   - 包含: 完整的鼓组样本
   - 适合: Rock/Pop风格

### 方案C: 使用开源样本库

**Hydrogen Drum Kits**:
```bash
# 如果安装了Hydrogen Drum Machine
# 样本位置: /usr/share/hydrogen/data/drumkits/
# 或 C:\Program Files\Hydrogen\data\drumkits\
```

## 🛠️ 下载后的处理步骤

### 1. 检查音频格式

使用Audacity或其他音频编辑器检查:
- 采样率是否为44100 Hz
- 位深是否为16-bit
- 是否为单声道

### 2. 格式转换（如果需要）

**使用Audacity**:
1. 打开音频文件
2. 菜单: Tracks → Stereo Track to Mono (如果是立体声)
3. 菜单: Tracks → Resample → 44100 Hz
4. 菜单: File → Export → Export as WAV
5. 设置: PCM signed 16-bit

**使用FFmpeg命令行**:
```bash
# 转换为正确格式
ffmpeg -i input.mp3 -ar 44100 -ac 1 -sample_fmt s16 output.wav
```

### 3. 调整音量

确保各个样本音量相对平衡:
```bash
# 使用FFmpeg标准化音量
ffmpeg -i input.wav -af "loudnorm" output.wav
```

### 4. 裁剪静音部分

移除开头和结尾的静音:
- 在Audacity中使用 Effect → Truncate Silence

## 📋 推荐的样本特征

### Rock音色组
- **Kick**: 深沉有力，低频丰富
- **Snare**: 明亮清脆，有回响
- **OpenHat**: 金属质感，延音自然
- **HiHat**: 金属质感，短促
- **Tom**: 中低频饱满
- **Crash**: 响亮，持续时间长

### Jazz音色组
- **Kick**: 柔和，低频适中
- **Snare**: 温暖，有刷子质感
- **OpenHat**: 柔和，开镲延音自然
- **HiHat**: 柔和，闭镲短促
- **Tom**: 温暖，有共鸣
- **Crash**: 温和，不刺耳

### Electronic音色组
- **Kick**: 电子合成，低频强劲
- **Snare**: 数字化，清晰
- **OpenHat**: 合成开镲音色
- **HiHat**: 合成闭镲音色
- **Tom**: 电子通鼓
- **Crash**: 电子效果

## 🎯 快速开始示例

### 最简单的方法

1. **访问这个链接**:
   ```
   https://freesound.org/people/DWSD/packs/16152/
   ```
   这是一个免费的鼓组音色包

2. **下载6个样本**:
   - 选择kick、snare、openhat、hihat、tom、crash
   - 下载为WAV格式

3. **放入项目**:
   ```bash
   cp kick.wav assets/samples/rock/
   cp snare.wav assets/samples/rock/
   cp openhat.wav assets/samples/rock/
   cp hihat.wav assets/samples/rock/
   cp tom.wav assets/samples/rock/
   cp crash.wav assets/samples/rock/
   ```

4. **转换**:
   ```bash
   cd tools
   ./convert_all_samples.sh
   ```

## ⚠️ 版权注意事项

确保下载的样本符合以下条件之一:
- ✅ CC0 (公共领域)
- ✅ CC-BY (需署名)
- ✅ Public Domain
- ✅ 明确标注"Free for commercial use"

避免使用:
- ❌ 有版权保护的商业样本
- ❌ 未明确许可的样本
- ❌ "仅供个人使用"的样本

## 🔧 故障排除

### 问题: 找不到合适的样本
**解决**: 使用鼓机软件生成，如Hydrogen Drum Machine

### 问题: 下载的是MP3格式
**解决**: 使用FFmpeg或Audacity转换为WAV

### 问题: 音量不一致
**解决**: 使用音频编辑器标准化音量

## 📞 需要帮助？

如果你在获取样本时遇到困难:
1. 查看 `assets/README.md` 获取详细说明
2. 参考 `docs/development.md` 了解音频处理
3. 使用当前的占位数据先测试系统功能

## 🎁 临时解决方案

如果暂时无法获取真实样本，可以:
1. 使用当前的占位数据（简单正弦波）进行功能测试
2. 使用在线鼓机生成简单的鼓声
3. 录制手机上的鼓机APP输出

---

**记住**: 项目已经可以运行，音频样本只是为了更好的音质体验！
