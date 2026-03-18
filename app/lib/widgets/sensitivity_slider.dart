import 'package:flutter/material.dart';

/// 灵敏度滑块组件
class SensitivitySlider extends StatelessWidget {
  final int value;
  final ValueChanged<int> onChanged;
  final String? label;

  const SensitivitySlider({
    super.key,
    required this.value,
    required this.onChanged,
    this.label,
  });

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          children: [
            Text(
              label ?? '灵敏度',
              style: const TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
            ),
            const Spacer(),
            Text(
              '$value%',
              style: const TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
          ],
        ),
        const SizedBox(height: 8),
        Slider(
          value: value.toDouble(),
          min: 0,
          max: 100,
          divisions: 20,
          label: '$value%',
          onChanged: (v) => onChanged(v.toInt()),
        ),
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text('低', style: TextStyle(color: Colors.grey[600])),
            Text('高', style: TextStyle(color: Colors.grey[600])),
          ],
        ),
      ],
    );
  }
}
