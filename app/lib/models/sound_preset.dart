/// 音色预设模型
class SoundPreset {
  final int id;
  final String name;
  final String description;

  SoundPreset({
    required this.id,
    required this.name,
    required this.description,
  });

  static List<SoundPreset> getPresets() {
    return [
      SoundPreset(
        id: 0,
        name: 'Rock',
        description: '摇滚风格，强劲有力',
      ),
      SoundPreset(
        id: 1,
        name: 'Jazz',
        description: '爵士风格，柔和细腻',
      ),
      SoundPreset(
        id: 2,
        name: 'Electronic',
        description: '电子风格，现代感强',
      ),
    ];
  }
}
