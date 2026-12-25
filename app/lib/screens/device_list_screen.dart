import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../models/device_info.dart';
import '../services/device_manager.dart';
import '../widgets/device_card.dart';

/// 设备列表页面
class DeviceListScreen extends StatefulWidget {
  const DeviceListScreen({super.key});

  @override
  State<DeviceListScreen> createState() => _DeviceListScreenState();
}

class _DeviceListScreenState extends State<DeviceListScreen> {
  bool _isRefreshing = false;

  @override
  void initState() {
    super.initState();
    // Devices can be paired while this page is not open. Refresh when the
    // page is entered so newly discovered, unconfigured devices are visible.
    WidgetsBinding.instance.addPostFrameCallback((_) {
      if (mounted) {
        _refresh();
      }
    });
  }

  Future<void> _refresh() async {
    if (_isRefreshing) return;

    setState(() => _isRefreshing = true);

    try {
      // ✅ 正确：使用 mounted 检查，并在异步操作前获取 Provider
      final deviceManager = context.read<DeviceManager>();
      await deviceManager.refreshDevices();
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('刷新失败: $e')),
        );
      }
    } finally {
      if (mounted) {
        setState(() => _isRefreshing = false);
      }
    }
  }

  Future<void> _deleteDevice(String mac) async {
    // ✅ 正确：使用单独的 BuildContext 变量避免混淆
    final confirmed = await showDialog<bool>(
      context: context,
      builder: (dialogContext) => AlertDialog(
        title: const Text('确认删除'),
        content: const Text('确定要移除这个设备吗？'),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(dialogContext, false),
            child: const Text('取消'),
          ),
          TextButton(
            onPressed: () => Navigator.pop(dialogContext, true),
            child: const Text('删除', style: TextStyle(color: Colors.red)),
          ),
        ],
      ),
    );

    if (confirmed == true && mounted) {
      try {
        // ✅ 正确：在异步操作前获取 Provider
        final deviceManager = context.read<DeviceManager>();
        final success = await deviceManager.removeDevice(mac);

        if (success && mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('设备已移除')),
          );
        } else if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(content: Text(deviceManager.errorMessage ?? '删除失败')),
          );
        }
      } catch (e) {
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(content: Text('删除失败: $e')),
          );
        }
      }
    }
  }

  Future<void> _editDevice(DeviceInfo device) async {
    final nameController = TextEditingController(text: device.name);
    int drumType = device.drumType;
    int volume = device.volume;
    int sensitivity = device.sensitivity;

    final saved = await showDialog<bool>(
      context: context,
      builder: (dialogContext) => StatefulBuilder(
        builder: (context, setDialogState) => AlertDialog(
          title: Text(device.configured ? '编辑设备' : '配置新设备'),
          content: SingleChildScrollView(
            child: Column(
              mainAxisSize: MainAxisSize.min,
              children: [
                TextField(
                  controller: nameController,
                  decoration: const InputDecoration(labelText: '设备名称'),
                ),
                const SizedBox(height: 12),
                DropdownButtonFormField<int>(
                  value: drumType,
                  decoration: const InputDecoration(labelText: '绑定鼓类型'),
                  items: const [
                    DropdownMenuItem(value: 0, child: Text('底鼓 (Kick)')),
                    DropdownMenuItem(value: 1, child: Text('军鼓 (Snare)')),
                    DropdownMenuItem(value: 2, child: Text('开镲 (OpenHat)')),
                    DropdownMenuItem(value: 3, child: Text('闭镲 (HiHat)')),
                    DropdownMenuItem(value: 4, child: Text('通鼓 (Tom)')),
                    DropdownMenuItem(value: 5, child: Text('吊镲 (Crash)')),
                  ],
                  onChanged: (value) {
                    if (value != null) {
                      setDialogState(() => drumType = value);
                    }
                  },
                ),
                const SizedBox(height: 12),
                Row(
                  children: [
                    const Text('设备音量'),
                    const Spacer(),
                    Text('$volume%'),
                  ],
                ),
                Slider(
                  value: volume.toDouble(),
                  min: 0,
                  max: 100,
                  divisions: 20,
                  onChanged: (value) =>
                      setDialogState(() => volume = value.toInt()),
                ),
                Row(
                  children: [
                    const Text('灵敏度'),
                    const Spacer(),
                    Text('$sensitivity%'),
                  ],
                ),
                Slider(
                  value: sensitivity.toDouble(),
                  min: 0,
                  max: 100,
                  divisions: 20,
                  onChanged: (value) =>
                      setDialogState(() => sensitivity = value.toInt()),
                ),
              ],
            ),
          ),
          actions: [
            TextButton(
              onPressed: () => Navigator.pop(dialogContext, false),
              child: const Text('取消'),
            ),
            FilledButton(
              onPressed: () => Navigator.pop(dialogContext, true),
              child: const Text('保存'),
            ),
          ],
        ),
      ),
    );

    if (saved == true && mounted) {
      final name = nameController.text.trim().isEmpty
          ? device.name
          : nameController.text.trim();
      final success = await context.read<DeviceManager>().setDeviceConfig(
            mac: device.mac,
            name: name,
            drumType: drumType,
            volume: volume,
            sensitivity: sensitivity,
          );
      if (success && mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          const SnackBar(content: Text('设备配置已保存')),
        );
      }
    }
    nameController.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('设备管理'),
        actions: [
          IconButton(
            icon: _isRefreshing
                ? const SizedBox(
                    width: 20,
                    height: 20,
                    child: CircularProgressIndicator(strokeWidth: 2),
                  )
                : const Icon(Icons.refresh),
            onPressed: _isRefreshing ? null : _refresh,
          ),
        ],
      ),
      body: Consumer<DeviceManager>(
        builder: (context, manager, child) {
          if (manager.devices.isEmpty) {
            final errorMessage = manager.errorMessage;
            return Center(
              child: Column(
                mainAxisAlignment: MainAxisAlignment.center,
                children: [
                  const Icon(Icons.devices_other, size: 80, color: Colors.grey),
                  const SizedBox(height: 20),
                  const Text(
                    '暂无设备',
                    style: TextStyle(fontSize: 20, color: Colors.grey),
                  ),
                  const SizedBox(height: 10),
                  Padding(
                    padding: const EdgeInsets.symmetric(horizontal: 32),
                    child: Text(
                      errorMessage ?? '请先配对端点设备',
                      textAlign: TextAlign.center,
                      style: TextStyle(
                        fontSize: 14,
                        color: errorMessage == null ? Colors.grey : Colors.red,
                      ),
                    ),
                  ),
                ],
              ),
            );
          }

          return ListView.builder(
            padding: const EdgeInsets.all(16),
            itemCount: manager.devices.length,
            itemBuilder: (context, index) {
              final device = manager.devices[index];
              return DeviceCard(
                device: device,
                onTap: () => _editDevice(device),
                onDelete: () => _deleteDevice(device.mac),
              );
            },
          );
        },
      ),
    );
  }
}
