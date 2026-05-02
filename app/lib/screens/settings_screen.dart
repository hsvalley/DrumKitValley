import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/device_manager.dart';
import '../widgets/volume_control.dart';

/// Settings page.
class SettingsScreen extends StatelessWidget {
  const SettingsScreen({super.key});

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('设置'),
      ),
      body: Consumer<DeviceManager>(
        builder: (context, deviceManager, child) {
          final config = deviceManager.config;

          if (config == null) {
            return const Center(
              child: CircularProgressIndicator(),
            );
          }

          return ListView(
            padding: const EdgeInsets.all(16),
            children: [
              const VolumeControl(),
              const SizedBox(height: 24),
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
                      children: const [
                        Text('无线电子架子鼓控制系统'),
                        SizedBox(height: 8),
                        Text('(c) 2024 DrumKit Valley'),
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
