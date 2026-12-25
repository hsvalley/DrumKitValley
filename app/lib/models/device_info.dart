/// 设备信息模型
class DeviceInfo {
  final String name;
  final String mac;
  final int drumType;
  final int volume;
  final int sensitivity;
  final bool configured;
  final int battery;
  final int rssi;
  final int lastSeen;

  DeviceInfo({
    required this.name,
    required this.mac,
    required this.drumType,
    required this.volume,
    required this.sensitivity,
    required this.configured,
    required this.battery,
    required this.rssi,
    required this.lastSeen,
  });

  factory DeviceInfo.fromJson(Map<String, dynamic> json) {
    return DeviceInfo(
      name: json['name'] as String,
      mac: json['mac'] as String,
      drumType: json['drum_type'] as int,
      volume: json['volume'] as int,
      sensitivity: json['sensitivity'] as int,
      configured: json['configured'] as bool,
      battery: json['battery'] as int,
      rssi: json['rssi'] as int,
      lastSeen: json['last_seen'] as int,
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'name': name,
      'mac': mac,
      'drum_type': drumType,
      'volume': volume,
      'sensitivity': sensitivity,
      'configured': configured,
      'battery': battery,
      'rssi': rssi,
      'last_seen': lastSeen,
    };
  }

  DeviceInfo copyWith({
    String? name,
    String? mac,
    int? drumType,
    int? volume,
    int? sensitivity,
    bool? configured,
    int? battery,
    int? rssi,
    int? lastSeen,
  }) {
    return DeviceInfo(
      name: name ?? this.name,
      mac: mac ?? this.mac,
      drumType: drumType ?? this.drumType,
      volume: volume ?? this.volume,
      sensitivity: sensitivity ?? this.sensitivity,
      configured: configured ?? this.configured,
      battery: battery ?? this.battery,
      rssi: rssi ?? this.rssi,
      lastSeen: lastSeen ?? this.lastSeen,
    );
  }

  String getDrumTypeName(int drumType) {
    switch (drumType) {
      case 0:
        return '底鼓 (Kick)';
      case 1:
        return '军鼓 (Snare)';
      case 2:
        return '开镲 (OpenHat)';
      case 3:
        return '闭镲 (HiHat)';
      case 4:
        return '通鼓 (Tom)';
      case 5:
        return '吊镲 (Crash)';
      default:
        return '未知';
    }
  }
}
