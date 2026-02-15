/// Represents streaming mode configuration using boolean flags
class StreamMode {
  final bool live;
  final bool record;

  const StreamMode({
    this.live = false,
    this.record = false,
  });

  // Factory constructors for common configurations
  factory StreamMode.off() => const StreamMode();
  
  factory StreamMode.liveOnly() => const StreamMode(live: true);
  
  factory StreamMode.recordOnly() => const StreamMode(record: true);
  
  factory StreamMode.both() => const StreamMode(live: true, record: true);

  // Helper methods
  bool get isActive => live || record;
  bool get isOff => !live && !record;
  bool get isLiveOnly => live && !record;
  bool get isRecordOnly => !live && record;
  bool get isBoth => live && record;

  // JSON serialization
  Map<String, dynamic> toJson() => {
    'live': live,
    'record': record,
  };

  factory StreamMode.fromJson(Map<String, dynamic> json) {
    return StreamMode(
      live: json['live'] ?? false,
      record: json['record'] ?? false,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is StreamMode &&
          runtimeType == other.runtimeType &&
          live == other.live &&
          record == other.record;

  @override
  int get hashCode => Object.hash(live, record);

  @override
  String toString() => 'StreamMode(live: $live, record: $record)';
}