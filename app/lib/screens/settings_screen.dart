import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/config_service.dart';
import '../widgets/sensitivity_slider.dart';

/// 设置页面
class SettingsScreen extends StatelessWidget {
  const SettingsScreen({super.key});

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('设置'),
      ),
      body: Consumer<ConfigService>(
        builder: (context, configService, child) {
          final config = configService.config;

          if (config == null) {
            return const Center(
              child: CircularProgressIndicator(),
            );
          }

          return ListView(
            padding: const EdgeInsets.all(16),
            children: [
              // 设备灵敏度设置
              if (config.devices.isNotEmpty) ...[
                const Text(
                  '设备灵敏度',
                  style: TextStyle(fontSize: 20, fontWeight: FontWeight.bold),
                ),
                const SizedBox(height: 16),
                ...config.devices.map((device) {
                  return Card(
                    child: Padding(
                      padding: const EdgeInsets.all(16),
                      child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          Text(
                            device.name,
                            style: const TextStyle(
                              fontSize: 16,
                              fontWeight: FontWeight.bold,
                            ),
                          ),
                          const SizedBox(height: 8),
                          SensitivitySlider(
                            value: device.sensitivity,
                            onChanged: (value) {
                              configService.setSensitivity(device.id, value);
                            },
                          ),
                        ],
                      ),
                    ),
                  );
                }),
              ] else ...[
                const Center(
                  child: Padding(
                    padding: EdgeInsets.all(32),
                    child: Text(
                      '暂无设备\n请先在设备管理中添加设备',
                      textAlign: TextAlign.center,
                      style: TextStyle(fontSize: 16, color: Colors.grey),
                    ),
                  ),
                ),
              ],

              const SizedBox(height: 24),

              // 关于信息
              Card(
                child: ListTile(
                  leading: const Icon(Icons.info_outline),
                  title: const Text('关于'),
                  subtitle: const Text('DrumKit Valley v1.0.0'),
                  onTap: () {
                    showAboutDialog(
                      context: context,
                      applicationName: 'DrumKit Valley',
                      applicationVersion: '1.0.0',
                      applicationIcon: const Icon(Icons.album, size: 48),
                      children: [
                        const Text('无线电子架子鼓控制系统'),
                        const SizedBox(height: 8),
                        const Text('© 2024 DrumKit Valley'),
                      ],
                    );
                  },
                ),
              ),
            ],
          );
        },
      ),
    );
  }
}
