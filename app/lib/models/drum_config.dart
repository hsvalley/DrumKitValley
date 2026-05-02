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
  final String name;
  final String mac;
  final int sensitivity;
  final int volume;
  final int drumType;
  final bool configured;

  DeviceConfig({
    required this.name,
    required this.mac,
    required this.sensitivity,
    required this.volume,
    required this.drumType,
    required this.configured,
  });

  factory DeviceConfig.fromJson(Map<String, dynamic> json) {
    return DeviceConfig(
      name: json['name'] as String,
      mac: json['mac'] as String,
      sensitivity: json['sensitivity'] as int,
      volume: json['volume'] as int,
      drumType: json['drum_type'] as int,
      configured: json['configured'] as bool,
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'name': name,
      'mac': mac,
      'sensitivity': sensitivity,
      'volume': volume,
      'drum_type': drumType,
      'configured': configured,
    };
  }
}
