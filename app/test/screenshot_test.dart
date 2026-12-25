import 'dart:io';
import 'dart:ui' as ui;

import 'package:flutter/material.dart';
import 'package:flutter/rendering.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';

import 'package:drumkit_valley/main.dart';
import 'package:drumkit_valley/screens/device_list_screen.dart';
import 'package:drumkit_valley/screens/settings_screen.dart';
import 'package:drumkit_valley/screens/sound_select_screen.dart';
import 'package:drumkit_valley/services/device_manager.dart';

/// Renders the real app UI against the built-in demo data and writes
/// store-ready screenshots (1080 x 2340) into assets/app_screenshots/raw.
///
/// Run with:
///   flutter test test/screenshot_test.dart
class _StoreScreenshotManager extends DeviceManager {
  /// 商店截图按“已连接真实设备”的界面呈现，不显示演示模式提示与入口。
  @override
  bool get isDemoMode => false;

  @override
  bool get showDemoEntry => false;
}

void main() {
  final outDir = Directory('../assets/app_screenshots/raw');

  Future<void> loadFonts() async {
    final files = <String, List<String>>{
      'Roboto': [
        r'D:\FlutterSDK\flutter\bin\cache\artifacts\material_fonts\roboto-regular.ttf',
        r'D:\FlutterSDK\flutter\bin\cache\artifacts\material_fonts\roboto-medium.ttf',
      ],
      'DengXian': [
        r'C:\Windows\Fonts\Deng.ttf',
        r'C:\Windows\Fonts\Dengb.ttf',
      ],
      'MaterialIcons': [
        r'D:\FlutterSDK\flutter\bin\cache\artifacts\material_fonts\materialicons-regular.otf',
      ],
    };
    for (final entry in files.entries) {
      final loader = FontLoader(entry.key);
      var loaded = false;
      for (final path in entry.value) {
        final f = File(path);
        if (f.existsSync()) {
          final bytes = f.readAsBytesSync();
          loader.addFont(Future.value(ByteData.sublistView(bytes)));
          loaded = true;
        }
      }
      if (loaded) {
        await loader.load();
      }
    }
  }

  Future<void> capture(
    WidgetTester tester,
    GlobalKey boundaryKey,
    String name,
  ) async {
    await tester.pumpAndSettle();
    final boundary =
        boundaryKey.currentContext!.findRenderObject() as RenderRepaintBoundary;
    final bytes = await tester.runAsync(() async {
      final image = await boundary.toImage(pixelRatio: 3.0);
      final data = await image.toByteData(format: ui.ImageByteFormat.png);
      image.dispose();
      return data!.buffer.asUint8List();
    });
    outDir.createSync(recursive: true);
    File('${outDir.path}/$name.png').writeAsBytesSync(bytes!);
  }

  Widget wrap(DeviceManager manager, GlobalKey key) {
    final theme = ThemeData(
      colorScheme: ColorScheme.fromSeed(seedColor: Colors.deepPurple),
      useMaterial3: true,
      fontFamily: 'DengXian',
      fontFamilyFallback: const ['Roboto'],
    );
    return RepaintBoundary(
      key: key,
      child: DrumKitValleyApp(manager: manager, theme: theme),
    );
  }

  testWidgets('capture store screenshots', (tester) async {
    await loadFonts();

    // Logical size 360 x 780 at DPR 3 -> 1080 x 2340 screenshots.
    tester.view.physicalSize = const Size(1080, 2340);
    tester.view.devicePixelRatio = 3.0;
    addTearDown(tester.view.reset);

    final key = GlobalKey();
    final manager = _StoreScreenshotManager();

    // 1. 未连接首页（不展示演示模式入口）
    await tester.pumpWidget(wrap(manager, key));
    await capture(tester, key, '01_home_connect');

    // 2. 已连接首页（按真实连接状态呈现，不显示演示提示条）
    await manager.enterDemoMode();
    await tester.pumpAndSettle();
    await capture(tester, key, '02_home_connected');

    // 3. 设备管理
    final nav = tester.state<NavigatorState>(find.byType(Navigator));
    nav.push(MaterialPageRoute(builder: (_) => const DeviceListScreen()));
    await tester.pumpAndSettle();
    await capture(tester, key, '03_device_list');

    // 4. 编辑设备弹窗
    await tester.tap(find.text('底鼓'));
    await tester.pumpAndSettle();
    await capture(tester, key, '04_device_edit');
    await tester.tap(find.text('取消'));
    await tester.pumpAndSettle();

    // 5. 音色选择（切到 Jazz）
    nav.push(MaterialPageRoute(builder: (_) => const SoundSelectScreen()));
    await tester.pumpAndSettle();
    await tester.tap(find.text('Jazz'));
    await tester.pumpAndSettle();
    await capture(tester, key, '05_sound_select');
    await tester.pump(const Duration(seconds: 3));
    await tester.pumpAndSettle();

    // 6. 设置
    nav.push(MaterialPageRoute(builder: (_) => const SettingsScreen()));
    await tester.pumpAndSettle();
    await capture(tester, key, '06_settings');

    // 7. 隐私政策
    await tester.tap(find.text('隐私政策'));
    await tester.pumpAndSettle();
    await capture(tester, key, '07_privacy_policy');
  });
}
