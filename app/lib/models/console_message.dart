import 'dart:math';

/// Represents a message in the console with a unique ID
class ConsoleDisplayMessage {
  final String id;
  final String content;
  final DateTime timestamp;
  
  ConsoleDisplayMessage({
    required this.content,
    DateTime? timestamp,
  }) : id = _generateId(),
       timestamp = timestamp ?? DateTime.now();
  
  /// Generate a unique ID for this message
  static String _generateId() {
    final timestamp = DateTime.now().microsecondsSinceEpoch;
    final random = Random().nextInt(10000);
    return 'msg_${timestamp}_$random';
  }
  
  /// Get formatted timestamp string for display
  String get formattedTimestamp {
    return timestamp.toString().substring(11, 19);
  }
  
  /// Get the full formatted message with timestamp
  String get formattedContent {
    return '[$formattedTimestamp] $content';
  }
  
  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is ConsoleDisplayMessage && other.id == id;
  }
  
  @override
  int get hashCode => id.hashCode;
}