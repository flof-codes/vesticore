/// Base class for orientation values without timestamp
class Orientation {
  final double pitch;
  final double roll;
  final double yaw;

  const Orientation({
    required this.pitch,
    required this.roll,
    required this.yaw,
  });

  Map<String, dynamic> toJson() {
    return {'pitch': pitch, 'roll': roll, 'yaw': yaw};
  }

  factory Orientation.fromJson(Map<String, dynamic> json) {
    return Orientation(
      pitch: (json['pitch'] as num).toDouble(),
      roll: (json['roll'] as num).toDouble(),
      yaw: (json['yaw'] as num).toDouble(),
    );
  }
}

/// Single orientation data point from the device with timestamp
class OrientationSample extends Orientation {
  final int timestamp;

  const OrientationSample({
    required this.timestamp,
    required super.pitch,
    required super.roll,
    required super.yaw,
  });

  @override
  Map<String, dynamic> toJson() {
    return {'timestamp': timestamp, ...super.toJson()};
  }

  factory OrientationSample.fromJson(Map<String, dynamic> json) {
    return OrientationSample(
      timestamp: json['timestamp'] as int,
      pitch: (json['pitch'] as num).toDouble(),
      roll: (json['roll'] as num).toDouble(),
      yaw: (json['yaw'] as num).toDouble(),
    );
  }
}
