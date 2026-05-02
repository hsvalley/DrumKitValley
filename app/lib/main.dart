import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import 'services/device_manager.dart';
import 'screens/home_screen.dart';

void main() {
  runApp(const DrumKitValleyApp());
}

class DrumKitValleyApp extends StatelessWidget {
  const DrumKitValleyApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MultiProvider(
      providers: [
        // ✅ 先创建 DeviceManager
        ChangeNotifierProvider<DeviceManager>(
          create: (_deviceManager) => DeviceManager(),
        ),
      ],
      child: MaterialApp(
        title: 'DrumKit Valley',
        theme: ThemeData(
          colorScheme: ColorScheme.fromSeed(seedColor: Colors.deepPurple),
          useMaterial3: true,
        ),
        home: const HomeScreen(),
      ),
    );
  }
}