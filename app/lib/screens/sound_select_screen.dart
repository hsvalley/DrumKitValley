import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/config_service.dart';
import '../models/sound_preset.dart';

/// 音色选择页面
class SoundSelectScreen extends StatelessWidget {
  const SoundSelectScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final presets = SoundPreset.getPresets();

    return Scaffold(
      appBar: AppBar(
        title: const Text('音色选择'),
      ),
      body: Consumer<ConfigService>(
        builder: (context, configService, child) {
          final currentPresetId = configService.config?.presetId ?? 0;

          return ListView.builder(
            padding: const EdgeInsets.all(16),
            itemCount: presets.length,
            itemBuilder: (context, index) {
              final preset = presets[index];
              final isSelected = preset.id == currentPresetId;

              return Card(
                color: isSelected ? Theme.of(context).colorScheme.primaryContainer : null,
                child: ListTile(
                  leading: Icon(
                    Icons.music_note,
                    size: 40,
                    color: isSelected ? Theme.of(context).colorScheme.primary : null,
                  ),
                  title: Text(
                    preset.name,
                    style: TextStyle(
                      fontSize: 18,
                      fontWeight: isSelected ? FontWeight.bold : FontWeight.normal,
                    ),
                  ),
                  subtitle: Text(preset.description),
                  trailing: isSelected
                      ? Icon(
                          Icons.check_circle,
                          color: Theme.of(context).colorScheme.primary,
                        )
                      : null,
                  onTap: () async {
                    final success = await configService.setSoundPreset(preset.id);
                    if (success && context.mounted) {
                      ScaffoldMessenger.of(context).showSnackBar(
                        SnackBar(content: Text('已切换到 ${preset.name} 音色')),
                      );
                    }
                  },
                ),
              );
            },
          );
        },
      ),
    );
  }
}
