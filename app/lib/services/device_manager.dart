import 'package:flutter/material.dart';
import '../services/tcp_client.dart';
import '../models/device_info.dart';
import '../models/drum_config.dart';

/// 设备管理服务
class DeviceManager extends ChangeNotifier {
  final TcpClient _tcpClient = TcpClient();
  List<DeviceInfo> _devices = [];
  bool _isConnected = false;
  String? _errorMessage;
  DrumConfig? _config;

  List<DeviceInfo> get devices => _devices;
  DrumConfig? get config => _config;

  bool get isConnected => _isConnected;
  String? get errorMessage => _errorMessage;

  /// 连接到中心设备
  Future<bool> connect() async {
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
    _tcpClient.disconnect();
    _isConnected = false;
    _devices = [];
    notifyListeners();
  }

  /// 刷新设备列表
  Future<void> refreshDevices() async {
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
    try {
      _errorMessage = null;
      await _tcpClient.removeDevice(mac);
      _devices = _devices.where((device) => device.mac != mac).toList();
      if (_config != null) {
        _config = DrumConfig(
          volume: _config!.volume,
          presetId: _config!.presetId,
          devices: _config!.devices.where((device) => device.mac != mac).toList(),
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
