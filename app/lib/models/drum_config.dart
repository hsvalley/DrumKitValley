/// 架子鼓配置模型
class DrumConfig {
  final int volume;
  final int presetId;
  final List<DeviceConfig> devices;

  DrumConfig({
    required this.volume,
    required this.presetId,
    required this.devices,
  });

  factory DrumConfig.fromJson(Map<String, dynamic> json) {
    return DrumConfig(
      volume: json['volume'] as int,
      presetId: json['preset_id'] as int,
      devices: (json['devices'] as List)
          .map((d) => DeviceConfig.fromJson(d as Map<String, dynamic>))
          .toList(),
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'volume': volume,
      'preset_id': presetId,
      'devices': devices.map((d) => d.toJson()).toList(),
    };
  }
}

/// 设备配置
class DeviceConfig {
  final int id;
  final String name;
  final int sensitivity;
  final int drumTypeDown;
  final int drumTypeUp;
  final int drumTypeHoriz;

  DeviceConfig({
    required this.id,
    required this.name,
    required this.sensitivity,
    required this.drumTypeDown,
    required this.drumTypeUp,
    required this.drumTypeHoriz,
  });

  factory DeviceConfig.fromJson(Map<String, dynamic> json) {
    return DeviceConfig(
      id: json['id'] as int,
      name: json['name'] as String,
      sensitivity: json['sensitivity'] as int,
      drumTypeDown: json['drum_type_down'] as int,
      drumTypeUp: json['drum_type_up'] as int,
      drumTypeHoriz: json['drum_type_horiz'] as int,
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'id': id,
      'name': name,
      'sensitivity': sensitivity,
      'drum_type_down': drumTypeDown,
      'drum_type_up': drumTypeUp,
      'drum_type_horiz': drumTypeHoriz,
    };
  }
}
