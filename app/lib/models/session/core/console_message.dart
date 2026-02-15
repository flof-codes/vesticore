/// Console/debug message from device or app
class ConsoleMessage {
  final int timestamp;
  final String message;

  const ConsoleMessage({required this.timestamp, required this.message});

  Map<String, dynamic> toJson() {
    return {'timestamp': timestamp, 'message': message};
  }

  factory ConsoleMessage.fromJson(Map<String, dynamic> json) {
    return ConsoleMessage(
      timestamp: json['timestamp'] as int,
      message: json['message'] as String,
    );
  }
}
