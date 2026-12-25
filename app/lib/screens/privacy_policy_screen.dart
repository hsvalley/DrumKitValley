import 'package:flutter/material.dart';

/// 应用内隐私政策页面（上架合规用途）。
class PrivacyPolicyScreen extends StatelessWidget {
  const PrivacyPolicyScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final sectionStyle = Theme.of(context).textTheme.titleMedium?.copyWith(
          fontWeight: FontWeight.bold,
        );
    final bodyStyle = Theme.of(context).textTheme.bodyMedium?.copyWith(
          height: 1.6,
        );

    return Scaffold(
      appBar: AppBar(title: const Text('隐私政策')),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Text(
            'DrumKit Valley 隐私政策',
            style: Theme.of(context).textTheme.titleLarge?.copyWith(
                  fontWeight: FontWeight.bold,
                ),
          ),
          const SizedBox(height: 4),
          Text(
            '更新日期：2026年2月',
            style: Theme.of(context).textTheme.bodySmall,
          ),
          const SizedBox(height: 16),
          Text('一、概述', style: sectionStyle),
          const SizedBox(height: 6),
          Text(
            'DrumKit Valley 是一款无线电子架子鼓控制应用。'
            '本应用通过局域网与用户自有的架子鼓中心设备通信。'
            '我们非常重视你的隐私，本应用不收集、不存储、不上传任何个人信息。',
            style: bodyStyle,
          ),
          const SizedBox(height: 16),
          Text('二、我们不收集哪些信息', style: sectionStyle),
          const SizedBox(height: 6),
          Text(
            '本应用不要求注册账号，不收集姓名、手机号、邮箱、位置、通讯录、'
            '相册、麦克风、相机、设备标识符（如 IMEI、OAID）等任何个人信息，'
            '也不包含广告或行为统计分析 SDK。',
            style: bodyStyle,
          ),
          const SizedBox(height: 16),
          Text('三、应用权限说明', style: sectionStyle),
          const SizedBox(height: 6),
          Text(
            '· 网络访问（INTERNET）：用于通过局域网连接你的架子鼓中心设备，'
            '发送音量、音色、灵敏度等控制指令。\n'
            '· 查看网络状态（ACCESS_NETWORK_STATE）：用于判断当前是否已连接'
            '架子鼓设备的无线网络，并在未连接时给出提示。',
            style: bodyStyle,
          ),
          const SizedBox(height: 16),
          Text('四、设备通信数据', style: sectionStyle),
          const SizedBox(height: 6),
          Text(
            '应用与硬件设备之间传输的设备名称、MAC 地址、电量、信号强度、'
            '音量与灵敏度配置等数据，仅用于在本地展示和调整你的架子鼓设置，'
            '不会离开你的手机与局域网，也不会被我们获取或保存。',
            style: bodyStyle,
          ),
          const SizedBox(height: 16),
          Text('五、演示模式', style: sectionStyle),
          const SizedBox(height: 6),
          Text(
            '演示模式使用内置示例数据，不连接真实设备，也不涉及网络通信。'
            '退出演示模式后，示例数据会被清空。',
            style: bodyStyle,
          ),
          const SizedBox(height: 16),
          Text('六、第三方服务', style: sectionStyle),
          const SizedBox(height: 6),
          Text(
            '本应用未接入任何第三方 SDK 或第三方服务，不会向任何第三方'
            '共享或转让你的信息。',
            style: bodyStyle,
          ),
          const SizedBox(height: 16),
          Text('七、联系我们', style: sectionStyle),
          const SizedBox(height: 6),
          Text(
            '如对本隐私政策有任何疑问或建议，请通过应用商店页面中的开发者'
            '联系方式与我们联系。',
            style: bodyStyle,
          ),
          const SizedBox(height: 24),
        ],
      ),
    );
  }
}
