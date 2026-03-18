import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/config_service.dart';

/// 音量控制组件
class VolumeControl extends StatelessWidget {
  const VolumeControl({super.key});

  @override
  Widget build(BuildContext context) {
    return Consumer<ConfigService>(
      builder: (context, configService, child) {
        final volume = configService.config?.volume ?? 80;

        return Card(
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Row(
                  children: [
                    const Icon(Icons.volume_up, size: 28),
                    const SizedBox(width: 12),
                    const Text(
                      '主音量',
                      style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
                    ),
                    const Spacer(),
                    Text(
                      '$volume%',
                      style: const TextStyle(fontSize: 20, fontWeight: FontWeight.bold),
                    ),
                  ],
                ),
                const SizedBox(height: 8),
                Slider(
                  value: volume.toDouble(),
                  min: 0,
                  max: 100,
                  divisions: 20,
                  label: '$volume%',
                  onChanged: (value) {
                    configService.setVolume(value.toInt());
                  },
                ),
              ],
            ),
          ),
        );
      },
    );
  }
}
