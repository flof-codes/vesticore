import '../protocol_types.dart';
import 'protocol_handler.dart';

/// Handles exercise phase markers: COUNTDOWN_N, START_TRACKING, START_DATA_TRANSFER
class PhaseMarkerHandler extends BaseProtocolHandler {
  static final _countdownRegex = RegExp(r'^COUNTDOWN_(\d+)$');

  @override
  bool canHandle(String message) {
    final trimmed = message.trim();
    return _countdownRegex.hasMatch(trimmed) ||
        trimmed == 'START_TRACKING' ||
        trimmed == 'START_DATA_TRANSFER';
  }

  @override
  ProtocolMessage? handle(String message) {
    if (!canHandle(message)) return null;

    final trimmed = message.trim();

    // Handle COUNTDOWN_N
    final countdownMatch = _countdownRegex.firstMatch(trimmed);
    if (countdownMatch != null) {
      final seconds = int.parse(countdownMatch.group(1)!);
      return ProtocolMessage(
        type: ProtocolMessageType.countdown,
        rawContent: message,
        parsedData: {'seconds': seconds},
      );
    }

    if (trimmed == 'START_TRACKING') {
      return ProtocolMessage(
        type: ProtocolMessageType.trackingStart,
        rawContent: message,
      );
    }

    if (trimmed == 'START_DATA_TRANSFER') {
      return ProtocolMessage(
        type: ProtocolMessageType.dataTransferStart,
        rawContent: message,
      );
    }

    return null;
  }

  @override
  int get priority => 10; // Same priority as exercise markers
}
