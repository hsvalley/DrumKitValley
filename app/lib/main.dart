import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import 'services/device_manager.dart';
import 'screens/home_screen.dart';

void main() {
  runApp(const DrumKitValleyApp());
}

class DrumKitValleyApp extends StatelessWidget {
  /// Optional manager injection, used by tests / screenshot generation.
  final DeviceManager? manager;

  /// Optional theme override, used by tests / screenshot generation.
  final ThemeData? theme;

  const DrumKitValleyApp({super.key, this.manager, this.theme});

  @override
  Widget build(BuildContext context) {
    return MultiProvider(
      providers: [
        ChangeNotifierProvider<DeviceManager>(
          create: (_) => manager ?? DeviceManager(),
        ),
      ],
      child: MaterialApp(
        title: 'DrumKit Valley',
        debugShowCheckedModeBanner: false,
        theme: theme ??
            ThemeData(
              colorScheme: ColorScheme.fromSeed(seedColor: Colors.deepPurple),
              useMaterial3: true,
            ),
        home: const HomeScreen(),
      ),
    );
  }
}
