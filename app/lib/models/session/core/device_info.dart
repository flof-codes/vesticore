/// Device information captured during a session.
///
/// Contains hardware and firmware version information about the device
/// that was used to record the session.
class DeviceInfo {
  /// Unique device identifier (optional, may not be available on all devices)
  final String? deviceId;

  /// Firmware version running on the device
  final String firmwareVersion;

  /// Hardware version of the device
  final String hardwareVersion;

  const DeviceInfo({
    this.deviceId,
    required this.firmwareVersion,
    required this.hardwareVersion,
  });

  Map<String, dynamic> toJson() {
    return {
      if (deviceId != null) 'deviceId': deviceId,
      'firmwareVersion': firmwareVersion,
      'hardwareVersion': hardwareVersion,
    };
  }

  factory DeviceInfo.fromJson(Map<String, dynamic> json) {
    return DeviceInfo(
      deviceId: json['deviceId'] as String?,
      firmwareVersion: json['firmwareVersion'] as String? ?? 'unknown',
      hardwareVersion: json['hardwareVersion'] as String? ?? 'unknown',
    );
  }

  @override
  String toString() {
    return 'DeviceInfo(deviceId: $deviceId, firmware: $firmwareVersion, hardware: $hardwareVersion)';
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is DeviceInfo &&
        other.deviceId == deviceId &&
        other.firmwareVersion == firmwareVersion &&
        other.hardwareVersion == hardwareVersion;
  }

  @override
  int get hashCode =>
      deviceId.hashCode ^ firmwareVersion.hashCode ^ hardwareVersion.hashCode;
}
