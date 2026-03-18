import 'package:flutter/material.dart';
import 'screens/home_screen.dart';

void main() {
  runApp(const DrumKitValleyApp());
}

class DrumKitValleyApp extends StatelessWidget {
  const DrumKitValleyApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'DrumKit Valley',
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(seedColor: Colors.deepPurple),
        useMaterial3: true,
      ),
      home: const HomeScreen(),
    );
  }
}
