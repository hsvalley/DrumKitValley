import 'package:flutter_test/flutter_test.dart';

import 'package:drumkit_valley/main.dart';
import 'package:drumkit_valley/services/device_manager.dart';

void main() {
  testWidgets('home shows connect button and demo entry', (tester) async {
    await tester.pumpWidget(const DrumKitValleyApp());
    await tester.pump();

    expect(find.text('未连接到架子鼓'), findsOneWidget);
    expect(find.text('连接'), findsOneWidget);
    expect(find.text('演示模式（无需硬件）'), findsOneWidget);
  });

  testWidgets('demo mode exposes sample devices and config', (tester) async {
    final manager = DeviceManager();
    await tester.runAsync(() async {
      await manager.enterDemoMode();
    });
    await tester.pumpWidget(DrumKitValleyApp(manager: manager));
    await tester.pumpAndSettle();

    expect(find.text('设备管理'), findsOneWidget);
    expect(manager.isConnected, isTrue);
    expect(manager.devices.length, 4);
    expect(manager.config?.volume, 80);
    expect(manager.config?.presetId, 0);

    await tester.runAsync(() async {
      await manager.setVolume(55);
      await manager.setSoundPreset(2);
      await manager.setDeviceConfig(
        mac: 'D4:8A:FC:12:34:04',
        name: '通鼓',
        drumType: 4,
        volume: 70,
        sensitivity: 66,
      );
      await manager.removeDevice('D4:8A:FC:12:34:03');
    });

    expect(manager.config?.volume, 55);
    expect(manager.config?.presetId, 2);
    expect(manager.devices.length, 3);
    final tom = manager.devices.firstWhere((d) => d.mac == 'D4:8A:FC:12:34:04');
    expect(tom.configured, isTrue);
    expect(tom.sensitivity, 66);

    manager.exitDemoMode();
    expect(manager.isConnected, isFalse);
    expect(manager.devices, isEmpty);
  });
}
