import 'package:flutter/material.dart';
import '../services/tcp_client.dart';
import '../models/device_info.dart';

/// 设备管理服务
class DeviceManager extends ChangeNotifier {
  final TcpClient _tcpClient = TcpClient();
  List<DeviceInfo> _devices = [];
  bool _isConnected = false;
  String? _errorMessage;

  List<DeviceInfo> get devices => _devices;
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

  /// 配对新设备
  Future<bool> pairDevice(String mac, String name, int drumTypeDown, int drumTypeUp, int drumTypeHoriz) async {
    try {
      _errorMessage = null;
      await _tcpClient.pairDevice(mac, name, drumTypeDown, drumTypeUp, drumTypeHoriz);
      await refreshDevices();
      return true;
    } catch (e) {
      _errorMessage = '配对设备失败: $e';
      notifyListeners();
      return false;
    }
  }

  /// 移除设备
  Future<bool> removeDevice(int deviceId) async {
    try {
      _errorMessage = null;
      await _tcpClient.removeDevice(deviceId);
      await refreshDevices();
      return true;
    } catch (e) {
      _errorMessage = '移除设备失败: $e';
      notifyListeners();
      return false;
    }
  }

  TcpClient get tcpClient => _tcpClient;
}
