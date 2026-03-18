import 'package:flutter/material.dart';
import '../models/device_info.dart';

/// 设备卡片组件
class DeviceCard extends StatelessWidget {
  final DeviceInfo device;
  final VoidCallback? onTap;
  final VoidCallback? onDelete;

  const DeviceCard({
    super.key,
    required this.device,
    this.onTap,
    this.onDelete,
  });

  @override
  Widget build(BuildContext context) {
    return Card(
      child: ListTile(
        leading: _buildDeviceIcon(),
        title: Text(
          device.name,
          style: const TextStyle(fontWeight: FontWeight.bold),
        ),
        subtitle: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Text('向下: ${device.getDrumTypeName(device.drumTypeDown)} | '
                 '向上: ${device.getDrumTypeName(device.drumTypeUp)} | '
                 '横向: ${device.getDrumTypeName(device.drumTypeHoriz)}'),
            Text('MAC: ${device.mac}'),
            Row(
              children: [
                Icon(Icons.battery_full, size: 16, color: _getBatteryColor()),
                const SizedBox(width: 4),
                Text('${device.battery}%'),
                const SizedBox(width: 16),
                Icon(Icons.signal_cellular_alt, size: 16, color: _getSignalColor()),
                const SizedBox(width: 4),
                Text('${device.rssi} dBm'),
              ],
            ),
          ],
        ),
        trailing: onDelete != null
            ? IconButton(
                icon: const Icon(Icons.delete, color: Colors.red),
                onPressed: onDelete,
              )
            : null,
        onTap: onTap,
      ),
    );
  }

  Widget _buildDeviceIcon() {
    IconData icon;
    // 使用向下运动的鼓类型作为图标
    switch (device.drumTypeDown) {
      case 0:
        icon = Icons.album; // 底鼓
        break;
      case 1:
        icon = Icons.circle; // 军鼓
        break;
      case 2:
        icon = Icons.radio_button_checked; // 踩镲
        break;
      case 3:
        icon = Icons.lens; // 吊镲
        break;
      default:
        icon = Icons.device_unknown;
    }
    return Icon(icon, size: 40);
  }

  Color _getBatteryColor() {
    if (device.battery > 50) return Colors.green;
    if (device.battery > 20) return Colors.orange;
    return Colors.red;
  }

  Color _getSignalColor() {
    if (device.rssi > -50) return Colors.green;
    if (device.rssi > -70) return Colors.orange;
    return Colors.red;
  }
}
