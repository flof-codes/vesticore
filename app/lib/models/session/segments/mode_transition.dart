/// Represents a transition between modes
class ModeTransition {
  final int fromMode;
  final int toMode;
  final int sampleIndex;
  final int timestamp;
  final String reason;

  const ModeTransition({
    required this.fromMode,
    required this.toMode,
    required this.sampleIndex,
    required this.timestamp,
    required this.reason,
  });

  Map<String, dynamic> toJson() {
    return {
      'timestamp': timestamp,
      'reason': reason,
      'fromMode': fromMode,
      'toMode': toMode,
      'sampleIndex': sampleIndex,
    };
  }

  factory ModeTransition.fromJson(Map<String, dynamic> json) {
    return ModeTransition(
      fromMode: json['fromMode'] as int,
      toMode: json['toMode'] as int,
      sampleIndex: json['sampleIndex'] as int,
      timestamp: json['timestamp'] as int,
      reason: json['reason'] as String,
    );
  }

  static ModeTransition? fromMetadata(String key, String value) {
    // Try numeric format first: "transition_0_to_1" -> "sample:301,time:30000,type:duration"
    final numericMatch = RegExp(r'transition_(\d+)_to_(\d+)').firstMatch(key);
    if (numericMatch != null) {
      final fromMode = int.parse(numericMatch.group(1)!);
      final toMode = int.parse(numericMatch.group(2)!);
      return _parseTransitionValue(value, fromMode, toMode);
    }
    return null;
  }

  /// Parse transition value format: "sample:301,time:30000,type:duration"
  static ModeTransition? _parseTransitionValue(
    String value,
    int fromMode,
    int toMode,
  ) {
    final parts = value.split(',');
    int? sampleIndex;
    int? timestamp;
    String reason = 'unknown';

    for (final part in parts) {
      final keyValue = part.split(':');
      if (keyValue.length == 2) {
        switch (keyValue[0]) {
          case 'sample':
            sampleIndex = int.tryParse(keyValue[1]);
            break;
          case 'time':
            timestamp = int.tryParse(keyValue[1]);
            break;
          case 'type':
            reason = keyValue[1];
            break;
        }
      }
    }

    if (sampleIndex == null || timestamp == null) return null;

    return ModeTransition(
      fromMode: fromMode,
      toMode: toMode,
      sampleIndex: sampleIndex,
      timestamp: timestamp,
      reason: reason,
    );
  }
}
