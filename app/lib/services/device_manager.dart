import 'package:flutter/material.dart';
import '../services/tcp_client.dart';
import '../models/device_info.dart';
import '../models/drum_config.dart';

/// 设备管理服务
class DeviceManager extends ChangeNotifier {
  final TcpClient _tcpClient = TcpClient();
  List<DeviceInfo> _devices = [];
  bool _isConnected = false;
  bool _demoMode = false;
  String? _errorMessage;
  DrumConfig? _config;

  List<DeviceInfo> get devices => _devices;
  DrumConfig? get config => _config;

  bool get isConnected => _isConnected;
  bool get isDemoMode => _demoMode;
  String? get errorMessage => _errorMessage;

  /// 未连接页面是否展示“演示模式”入口。
  bool get showDemoEntry => true;

  /// 进入演示模式：不连接硬件，使用内置示例设备与配置。
  Future<void> enterDemoMode() async {
    _errorMessage = null;
    _demoMode = true;
    _isConnected = true;
    _loadDemoState();
    notifyListeners();
  }

  /// 退出演示模式，回到未连接状态。
  void exitDemoMode() {
    if (!_demoMode) return;
    _demoMode = false;
    _isConnected = false;
    _errorMessage = null;
    _devices = [];
    _config = null;
    notifyListeners();
  }

  void _loadDemoState() {
    _devices = [
      DeviceInfo(
        name: '底鼓',
        mac: 'D4:8A:FC:12:34:01',
        drumType: 0,
        volume: 85,
        sensitivity: 60,
        configured: true,
        battery: 92,
        rssi: -42,
        lastSeen: 0,
      ),
      DeviceInfo(
        name: '军鼓',
        mac: 'D4:8A:FC:12:34:02',
        drumType: 1,
        volume: 78,
        sensitivity: 72,
        configured: true,
        battery: 64,
        rssi: -55,
        lastSeen: 0,
      ),
      DeviceInfo(
        name: '闭镲',
        mac: 'D4:8A:FC:12:34:03',
        drumType: 3,
        volume: 70,
        sensitivity: 55,
        configured: true,
        battery: 38,
        rssi: -68,
        lastSeen: 0,
      ),
      DeviceInfo(
        name: '通鼓',
        mac: 'D4:8A:FC:12:34:04',
        drumType: 4,
        volume: 75,
        sensitivity: 50,
        configured: false,
        battery: 88,
        rssi: -48,
        lastSeen: 0,
      ),
    ];
    _config = DrumConfig(
      volume: 80,
      presetId: 0,
      devices: _devices.map(_toDeviceConfig).toList(),
    );
  }

  DeviceConfig _toDeviceConfig(DeviceInfo d) {
    return DeviceConfig(
      name: d.name,
      mac: d.mac,
      sensitivity: d.sensitivity,
      volume: d.volume,
      drumType: d.drumType,
      configured: d.configured,
    );
  }

  DrumConfig _copyConfig({
    int? volume,
    int? presetId,
    List<DeviceConfig>? devices,
  }) {
    final c = _config!;
    return DrumConfig(
      volume: volume ?? c.volume,
      presetId: presetId ?? c.presetId,
      devices: devices ?? c.devices,
    );
  }

  /// 连接到中心设备
  Future<bool> connect() async {
    if (_demoMode) {
      return true;
    }
    try {
      _errorMessage = null;
      await _tcpClient.connect('192.168.4.1', 8080);
      _isConnected = true;
      notifyListeners();

      // 连接成功后刷新设备列表
      await refreshDevices();
      return true;
    } catch (e) {
      _errorMessage = '连接失败: $e';
      _isConnected = false;
      notifyListeners();
      return false;
    }
  }

  /// 断开连接
  void disconnect() {
    if (_demoMode) {
      exitDemoMode();
      return;
    }
    _tcpClient.disconnect();
    _isConnected = false;
    _devices = [];
    notifyListeners();
  }

  /// 刷新设备列表
  Future<void> refreshDevices() async {
    if (_demoMode) {
      _errorMessage = null;
      notifyListeners();
      return;
    }
    try {
      _errorMessage = null;
      _devices = await _tcpClient.getDevices();
      notifyListeners();
    } catch (e) {
      _errorMessage = '刷新设备列表失败: $e';
      notifyListeners();
    }
  }

  /// 移除设备
  Future<bool> removeDevice(String mac) async {
    if (_demoMode) {
      _errorMessage = null;
      _devices = _devices.where((device) => device.mac != mac).toList();
      if (_config != null) {
        _config = _copyConfig(
          devices:
              _config!.devices.where((device) => device.mac != mac).toList(),
        );
      }
      notifyListeners();
      return true;
    }
    try {
      _errorMessage = null;
      await _tcpClient.removeDevice(mac);
      _devices = _devices.where((device) => device.mac != mac).toList();
      if (_config != null) {
        _config = DrumConfig(
          volume: _config!.volume,
          presetId: _config!.presetId,
          devices:
              _config!.devices.where((device) => device.mac != mac).toList(),
        );
      }
      notifyListeners();
      await loadConfig();
      return true;
    } catch (e) {
      _errorMessage = '移除设备失败: $e';
      notifyListeners();
      return false;
    }
  }

  /// 加载配置
  Future<void> loadConfig() async {
    if (_demoMode) {
      return;
    }
    try {
      _errorMessage = null;
      var data = await _tcpClient.getConfig();
      _config = DrumConfig.fromJson(data);
      notifyListeners();
    } catch (e) {
      _errorMessage = '加载配置失败: $e';
      notifyListeners();
    }
  }

  /// 设置音量
  Future<bool> setVolume(int volume) async {
    if (_demoMode) {
      _errorMessage = null;
      if (_config != null) {
        _config = _copyConfig(volume: volume);
      }
      notifyListeners();
      return true;
    }
    try {
      _errorMessage = null;
      await _tcpClient.setVolume(volume);
      if (_config != null) {
        _config = DrumConfig(
          volume: volume,
          presetId: _config!.presetId,
          devices: _config!.devices,
        );
        notifyListeners();
      }
      return true;
    } catch (e) {
      _errorMessage = '设置音量失败: $e';
      notifyListeners();
      return false;
    }
  }

  /// 设置音色预设
  Future<bool> setSoundPreset(int presetId) async {
    if (_demoMode) {
      _errorMessage = null;
      if (_config != null) {
        _config = _copyConfig(presetId: presetId);
      }
      notifyListeners();
      return true;
    }
    try {
      _errorMessage = null;
      await _tcpClient.setSoundPreset(presetId);
      if (_config != null) {
        _config = DrumConfig(
          volume: _config!.volume,
          presetId: presetId,
          devices: _config!.devices,
        );
        notifyListeners();
      }
      return true;
    } catch (e) {
      _errorMessage = '设置音色失败: $e';
      notifyListeners();
      return false;
    }
  }

  Future<bool> setDeviceConfig({
    required String mac,
    required String name,
    required int drumType,
    required int volume,
    required int sensitivity,
  }) async {
    if (_demoMode) {
      _errorMessage = null;
      _devices = _devices.map((device) {
        if (device.mac != mac) return device;
        return device.copyWith(
          name: name,
          drumType: drumType,
          volume: volume,
          sensitivity: sensitivity,
          configured: true,
        );
      }).toList();
      if (_config != null) {
        _config = _copyConfig(
          devices: _config!.devices.map((device) {
            if (device.mac != mac) return device;
            return DeviceConfig(
              name: name,
              mac: mac,
              sensitivity: sensitivity,
              volume: volume,
              drumType: drumType,
              configured: true,
            );
          }).toList(),
        );
      }
      notifyListeners();
      return true;
    }
    try {
      _errorMessage = null;
      await _tcpClient.setDeviceConfig(
        mac: mac,
        name: name,
        drumType: drumType,
        volume: volume,
        sensitivity: sensitivity,
      );
      await refreshDevices();
      await loadConfig();
      return true;
    } catch (e) {
      _errorMessage = '设置设备配置失败: $e';
      notifyListeners();
      return false;
    }
  }

  Future<bool> setSensitivityByMac(String mac, int sensitivity) async {
    if (_demoMode) {
      _errorMessage = null;
      _devices = _devices.map((device) {
        if (device.mac != mac) return device;
        return device.copyWith(sensitivity: sensitivity);
      }).toList();
      if (_config != null) {
        _config = _copyConfig(
          devices: _config!.devices.map((device) {
            if (device.mac != mac) return device;
            return DeviceConfig(
              name: device.name,
              mac: device.mac,
              sensitivity: sensitivity,
              volume: device.volume,
              drumType: device.drumType,
              configured: device.configured,
            );
          }).toList(),
        );
      }
      notifyListeners();
      return true;
    }
    try {
      _errorMessage = null;
      await _tcpClient.setSensitivity(mac, sensitivity);
      await refreshDevices();
      await loadConfig();
      return true;
    } catch (e) {
      _errorMessage = '设置灵敏度失败: $e';
      notifyListeners();
      return false;
    }
  }

  TcpClient get tcpClient => _tcpClient;
}
