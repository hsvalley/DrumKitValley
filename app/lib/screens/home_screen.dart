import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/device_manager.dart';
import '../services/config_service.dart';
import '../widgets/volume_control.dart';
import 'device_list_screen.dart';
import 'sound_select_screen.dart';
import 'settings_screen.dart';

class HomeScreen extends StatefulWidget {
  const HomeScreen({super.key});

  @override
  State<HomeScreen> createState() => _HomeScreenState();
}

class _HomeScreenState extends State<HomeScreen> {
  late DeviceManager _deviceManager;
  late ConfigService _configService;
  bool _isConnecting = false;

  @override
  void initState() {
    super.initState();
    _deviceManager = DeviceManager();
    _configService = ConfigService(_deviceManager.tcpClient);
  }

  Future<void> _connect() async {
    setState(() => _isConnecting = true);

    bool success = await _deviceManager.connect();

    if (success) {
      await _configService.loadConfig();
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          const SnackBar(content: Text('连接成功')),
        );
      }
    } else {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text(_deviceManager.errorMessage ?? '连接失败')),
        );
      }
    }

    setState(() => _isConnecting = false);
  }

  @override
  Widget build(BuildContext context) {
    return MultiProvider(
      providers: [
        ChangeNotifierProvider.value(value: _deviceManager),
        ChangeNotifierProvider.value(value: _configService),
      ],
      child: Scaffold(
        appBar: AppBar(
          title: const Text('DrumKit Valley'),
          backgroundColor: Theme.of(context).colorScheme.inversePrimary,
          actions: [
            Consumer<DeviceManager>(
              builder: (context, manager, child) {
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
        ],
      ),
    );
  }

  Widget _buildMainView() {
    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          // 音量控制
          const VolumeControl(),
          const SizedBox(height: 20),

          // 功能卡片
          _buildFeatureCard(
            icon: Icons.devices,
            title: '设备管理',
            subtitle: '查看和管理连接的设备',
            onTap: () {
              Navigator.push(
                context,
                MaterialPageRoute(builder: (context) => const DeviceListScreen()),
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
                MaterialPageRoute(builder: (context) => const SoundSelectScreen()),
              );
            },
          ),
          const SizedBox(height: 12),

          _buildFeatureCard(
            icon: Icons.settings,
            title: '设置',
            subtitle: '调整灵敏度和其他参数',
            onTap: () {
              Navigator.push(
                context,
                MaterialPageRoute(builder: (context) => const SettingsScreen()),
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
    _deviceManager.disconnect();
    super.dispose();
  }
}
