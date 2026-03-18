import 'dart:io';
import 'dart:convert';
import 'dart:async';
import '../models/device_info.dart';

/// TCP客户端服务
class TcpClient {
  Socket? _socket;
  int _seqCounter = 0;
  final Map<int, Completer<Map<String, dynamic>>> _pendingRequests = {};
  StreamSubscription? _subscription;

  bool get isConnected => _socket != null;

  /// 连接到服务器
  Future<void> connect(String host, int port) async {
    try {
      _socket = await Socket.connect(host, port, timeout: const Duration(seconds: 5));
      _subscription = _socket!.listen(
        _handleData,
        onError: (error) {
          print('Socket错误: $error');
          disconnect();
        },
        onDone: () {
          print('连接断开');
          disconnect();
        },
      );
      print('已连接到 $host:$port');
    } catch (e) {
      print('连接失败: $e');
      rethrow;
    }
  }

  /// 断开连接
  void disconnect() {
    _subscription?.cancel();
    _socket?.destroy();
    _socket = null;

    // 取消所有待处理的请求
    for (var completer in _pendingRequests.values) {
      if (!completer.isCompleted) {
        completer.completeError('连接已断开');
      }
    }
    _pendingRequests.clear();
  }

  /// 处理接收到的数据
  void _handleData(List<int> data) {
    try {
      String jsonStr = utf8.decode(data).trim();
      if (jsonStr.isEmpty) return;

      Map<String, dynamic> response = jsonDecode(jsonStr);
      int seq = response['seq'] as int;

      if (_pendingRequests.containsKey(seq)) {
        _pendingRequests[seq]!.complete(response);
        _pendingRequests.remove(seq);
      }
    } catch (e) {
      print('解析响应失败: $e');
    }
  }

  /// 发送命令
  Future<Map<String, dynamic>> sendCommand(
    String cmd,
    Map<String, dynamic>? params,
  ) async {
    if (_socket == null) {
      throw Exception('未连接到服务器');
    }

    int seq = _seqCounter++;
    Map<String, dynamic> request = {
      'cmd': cmd,
      'seq': seq,
      'params': params ?? {},
    };

    String jsonStr = '${jsonEncode(request)}\n';
    _socket!.write(jsonStr);

    Completer<Map<String, dynamic>> completer = Completer();
    _pendingRequests[seq] = completer;

    return completer.future.timeout(
      const Duration(seconds: 5),
      onTimeout: () {
        _pendingRequests.remove(seq);
        throw TimeoutException('请求超时');
      },
    );
  }

  /// 获取设备列表
  Future<List<DeviceInfo>> getDevices() async {
    var response = await sendCommand('get_devices', null);
    if (response['status'] != 'ok') {
      throw Exception(response['error'] ?? '获取设备列表失败');
    }

    List devices = response['data']['devices'] as List;
    return devices.map((d) => DeviceInfo.fromJson(d as Map<String, dynamic>)).toList();
  }

  /// 设置音量
  Future<void> setVolume(int volume) async {
    var response = await sendCommand('set_volume', {'volume': volume});
    if (response['status'] != 'ok') {
      throw Exception(response['error'] ?? '设置音量失败');
    }
  }

  /// 设置灵敏度
  Future<void> setSensitivity(int deviceId, int sensitivity) async {
    var response = await sendCommand('set_sensitivity', {
      'device_id': deviceId,
      'sensitivity': sensitivity,
    });
    if (response['status'] != 'ok') {
      throw Exception(response['error'] ?? '设置灵敏度失败');
    }
  }

  /// 设置音色预设
  Future<void> setSoundPreset(int presetId) async {
    var response = await sendCommand('set_sound_preset', {
      'preset_id': presetId,
    });
    if (response['status'] != 'ok') {
      throw Exception(response['error'] ?? '设置音色失败');
    }
  }

  /// 获取配置
  Future<Map<String, dynamic>> getConfig() async {
    var response = await sendCommand('get_config', null);
    if (response['status'] != 'ok') {
      throw Exception(response['error'] ?? '获取配置失败');
    }
    return response['data'] as Map<String, dynamic>;
  }

  /// 配对设备
  Future<int> pairDevice(String mac, String name, int drumTypeDown, int drumTypeUp, int drumTypeHoriz) async {
    var response = await sendCommand('pair_device', {
      'mac': mac,
      'name': name,
      'drum_type_down': drumTypeDown,
      'drum_type_up': drumTypeUp,
      'drum_type_horiz': drumTypeHoriz,
    });
    if (response['status'] != 'ok') {
      throw Exception(response['error'] ?? '配对设备失败');
    }
    return response['data']['device_id'] as int;
  }

  /// 移除设备
  Future<void> removeDevice(int deviceId) async {
    var response = await sendCommand('remove_device', {
      'device_id': deviceId,
    });
    if (response['status'] != 'ok') {
      throw Exception(response['error'] ?? '移除设备失败');
    }
  }
}
