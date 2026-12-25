import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/device_manager.dart';
import 'device_list_screen.dart';
import 'sound_select_screen.dart';
import 'settings_screen.dart';

class HomeScreen extends StatefulWidget {
  const HomeScreen({super.key});

  @override
  State<HomeScreen> createState() => _HomeScreenState();
}

class _HomeScreenState extends State<HomeScreen> {
  bool _isConnecting = false;

  Future<void> _connect() async {
    setState(() => _isConnecting = true);

    // ✅ 从 context 获取 DeviceManager
    final deviceManager = context.read<DeviceManager>();
    bool success = await deviceManager.connect();

    if (success) {
      await deviceManager.loadConfig();
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          const SnackBar(content: Text('连接成功')),
        );
      }
    } else {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text(deviceManager.errorMessage ?? '连接失败')),
        );
      }
    }

    setState(() => _isConnecting = false);
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('DrumKit Valley'),
        backgroundColor: Theme.of(context).colorScheme.inversePrimary,
        actions: [
          Consumer<DeviceManager>(
            builder: (context, manager, child) {
              if (manager.isDemoMode) {
                return IconButton(
                  icon: const Icon(Icons.exit_to_app),
                  tooltip: '退出演示模式',
                  onPressed: manager.exitDemoMode,
                );
              }
              return IconButton(
                icon: Icon(
                  manager.isConnected ? Icons.wifi : Icons.wifi_off,
                  color: manager.isConnected ? Colors.green : Colors.red,
                ),
                onPressed: manager.isConnected ? null : _connect,
              );
            },
          ),
        ],
      ),
      body: Consumer<DeviceManager>(
        builder: (context, manager, child) {
          if (!manager.isConnected) {
            return _buildConnectView();
          }
          return _buildMainView();
        },
      ),
    );
  }

  Widget _buildConnectView() {
    return Center(
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          const Icon(Icons.wifi_off, size: 80, color: Colors.grey),
          const SizedBox(height: 20),
          const Text(
            '未连接到架子鼓',
            style: TextStyle(fontSize: 20, color: Colors.grey),
          ),
          const SizedBox(height: 10),
          const Text(
            '请确保已连接到 DrumKitValley WiFi',
            style: TextStyle(fontSize: 14, color: Colors.grey),
          ),
          const SizedBox(height: 30),
          ElevatedButton.icon(
            onPressed: _isConnecting ? null : _connect,
            icon: _isConnecting
                ? const SizedBox(
                    width: 20,
                    height: 20,
                    child: CircularProgressIndicator(strokeWidth: 2),
                  )
                : const Icon(Icons.wifi),
            label: Text(_isConnecting ? '连接中...' : '连接'),
          ),
          const SizedBox(height: 8),
          if (context.watch<DeviceManager>().showDemoEntry)
            TextButton.icon(
              onPressed: _isConnecting
                  ? null
                  : () => context.read<DeviceManager>().enterDemoMode(),
              icon: const Icon(Icons.play_circle_outline),
              label: const Text('演示模式（无需硬件）'),
            ),
        ],
      ),
    );
  }

  Widget _buildMainView() {
    final isDemo = context.read<DeviceManager>().isDemoMode;
    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          if (isDemo) ...[
            Card(
              color: Theme.of(context).colorScheme.secondaryContainer,
              child: Padding(
                padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
                child: Row(
                  children: [
                    Icon(
                      Icons.info_outline,
                      size: 20,
                      color: Theme.of(context).colorScheme.onSecondaryContainer,
                    ),
                    const SizedBox(width: 8),
                    Expanded(
                      child: Text(
                        '演示模式：当前显示内置示例设备，不会与真实硬件通信',
                        style: TextStyle(
                          fontSize: 12,
                          color: Theme.of(context).colorScheme.onSecondaryContainer,
                        ),
                      ),
                    ),
                  ],
                ),
              ),
            ),
            const SizedBox(height: 12),
          ],
          // 音量控制
          // const VolumeControl(),
          // const SizedBox(height: 20),

          // 功能卡片
          _buildFeatureCard(
            icon: Icons.devices,
            title: '设备管理',
            subtitle: '查看和管理连接的设备',
            onTap: () {
              // ✅ 简化：直接跳转，Provider 在顶层
              Navigator.push(
                context,
                MaterialPageRoute(
                  builder: (context) => const DeviceListScreen(),
                ),
              );
            },
          ),
          const SizedBox(height: 12),

          _buildFeatureCard(
            icon: Icons.music_note,
            title: '音色选择',
            subtitle: '切换不同的鼓音色',
            onTap: () {
              Navigator.push(
                context,
                MaterialPageRoute(
                  builder: (context) => const SoundSelectScreen(),
                ),
              );
            },
          ),
          const SizedBox(height: 12),

          _buildFeatureCard(
            icon: Icons.settings,
            title: '设置',
            subtitle: '调整音量和系统信息',
            onTap: () {
              Navigator.push(
                context,
                MaterialPageRoute(
                  builder: (context) => const SettingsScreen(),
                ),
              );
            },
          ),
        ],
      ),
    );
  }

  Widget _buildFeatureCard({
    required IconData icon,
    required String title,
    required String subtitle,
    required VoidCallback onTap,
  }) {
    return Card(
      child: ListTile(
        leading: Icon(icon, size: 40, color: Theme.of(context).colorScheme.primary),
        title: Text(title, style: const TextStyle(fontSize: 18, fontWeight: FontWeight.bold)),
        subtitle: Text(subtitle),
        trailing: const Icon(Icons.chevron_right),
        onTap: onTap,
      ),
    );
  }

  @override
  void dispose() {
    // ✅ 注意：不要在 dispose 中调用 disconnect
    // 因为 DeviceManager 是全局的，断开连接应该由用户主动操作
    super.dispose();
  }
}
