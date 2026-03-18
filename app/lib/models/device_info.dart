/// 设备信息模型
class DeviceInfo {
  final int id;
  final String name;
  final String mac;
  final int drumTypeDown;
  final int drumTypeUp;
  final int drumTypeHoriz;
  final int battery;
  final int rssi;
  final int lastSeen;

  DeviceInfo({
    required this.id,
    required this.name,
    required this.mac,
    required this.drumTypeDown,
    required this.drumTypeUp,
    required this.drumTypeHoriz,
    required this.battery,
    required this.rssi,
    required this.lastSeen,
  });

  factory DeviceInfo.fromJson(Map<String, dynamic> json) {
    return DeviceInfo(
      id: json['id'] as int,
      name: json['name'] as String,
      mac: json['mac'] as String,
      drumTypeDown: json['drum_type_down'] as int,
      drumTypeUp: json['drum_type_up'] as int,
      drumTypeHoriz: json['drum_type_horiz'] as int,
      battery: json['battery'] as int,
      rssi: json['rssi'] as int,
      lastSeen: json['last_seen'] as int,
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'id': id,
      'name': name,
      'mac': mac,
      'drum_type_down': drumTypeDown,
      'drum_type_up': drumTypeUp,
      'drum_type_horiz': drumTypeHoriz,
      'battery': battery,
      'rssi': rssi,
      'last_seen': lastSeen,
    };
  }

  String getDrumTypeName(int drumType) {
    switch (drumType) {
      case 0:
        return '底鼓';
      case 1:
        return '军鼓';
      case 2:
        return '踩镲';
      case 3:
        return '吊镲';
      default:
        return '未知';
    }
  }
}
