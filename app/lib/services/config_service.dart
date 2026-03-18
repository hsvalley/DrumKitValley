import 'package:flutter/material.dart';
import '../services/tcp_client.dart';
import '../models/drum_config.dart';

/// 配置服务
class ConfigService extends ChangeNotifier {
  final TcpClient _tcpClient;
  DrumConfig? _config;
  String? _errorMessage;

  ConfigService(this._tcpClient);

  DrumConfig? get config => _config;
  String? get errorMessage => _errorMessage;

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

  /// 设置设备灵敏度
  Future<bool> setSensitivity(int deviceId, int sensitivity) async {
    try {
      _errorMessage = null;
      await _tcpClient.setSensitivity(deviceId, sensitivity);
      await loadConfig(); // 重新加载配置
      return true;
    } catch (e) {
      _errorMessage = '设置灵敏度失败: $e';
      notifyListeners();
      return false;
    }
  }
}
