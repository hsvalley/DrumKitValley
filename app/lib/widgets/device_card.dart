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
      child: InkWell(
        onTap: onTap,
        borderRadius: BorderRadius.circular(4),
        child: Padding(
          padding: const EdgeInsets.all(12),
          child: Row(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              _buildDeviceIcon(),
              const SizedBox(width: 12),
              Expanded(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(
                      device.name,
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                      style: const TextStyle(fontWeight: FontWeight.bold),
                    ),
                    const SizedBox(height: 4),
                    Text('鼓类型: ${device.getDrumTypeName(device.drumType)}'),
                    Text(
                      '音量: ${device.volume}% | 灵敏度: ${device.sensitivity}%',
                    ),
                    if (!device.configured)
                      const Text(
                        '待配置',
                        style: TextStyle(color: Colors.orange),
                      ),
                    Text(
                      'MAC: ${device.mac}',
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                    ),
                    const SizedBox(height: 2),
                    Wrap(
                      spacing: 16,
                      runSpacing: 4,
                      children: [
                        _StatusItem(
                          icon: Icons.battery_full,
                          color: _getBatteryColor(),
                          text: '${device.battery}%',
                        ),
                        _StatusItem(
                          icon: Icons.signal_cellular_alt,
                          color: _getSignalColor(),
                          text: '${device.rssi} dBm',
                        ),
                      ],
                    ),
                  ],
                ),
              ),
              if (onDelete != null) ...[
                const SizedBox(width: 4),
                IconButton(
                  icon: const Icon(Icons.delete, color: Colors.red),
                  onPressed: onDelete,
                  visualDensity: VisualDensity.compact,
                  tooltip: '删除',
                ),
              ],
            ],
          ),
        ),
      ),
    );
  }

  Widget _buildDeviceIcon() {
    IconData icon;
    switch (device.drumType) {
      case 0:
        icon = Icons.album; // 底鼓
        break;
      case 1:
        icon = Icons.circle; // 军鼓
        break;
      case 2:
        icon = Icons.radio_button_unchecked; // 开镲
        break;
      case 3:
        icon = Icons.radio_button_checked; // 闭镲
        break;
      case 4:
        icon = Icons.circle_outlined; // 通鼓
        break;
      case 5:
        icon = Icons.lens; // 吊镲
        break;
      default:
        icon = Icons.device_unknown;
    }
    return SizedBox(
      width: 40,
      child: Icon(icon, size: 40),
    );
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

class _StatusItem extends StatelessWidget {
  final IconData icon;
  final Color color;
  final String text;

  const _StatusItem({
    required this.icon,
    required this.color,
    required this.text,
  });

  @override
  Widget build(BuildContext context) {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: [
        Icon(icon, size: 16, color: color),
        const SizedBox(width: 4),
        Text(text),
      ],
    );
  }
}
