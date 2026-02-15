/// Classification of exercise activity type.
///
/// Used to categorize exercises for filtering and analysis.
enum ActivityType {
  /// Balance exercises (standing, weight shifting)
  balance,

  /// Walking exercises (gait training)
  walk,

  /// Jump and stabilize exercises
  stabilizationJump;

  /// Convert to JSON-compatible string (matches API format)
  String toJson() {
    switch (this) {
      case ActivityType.balance:
        return 'BALANCE';
      case ActivityType.walk:
        return 'WALK';
      case ActivityType.stabilizationJump:
        return 'STABILIZATION_JUMP';
    }
  }

  /// Parse from JSON string
  static ActivityType fromJson(String value) {
    switch (value.toUpperCase()) {
      case 'BALANCE':
        return ActivityType.balance;
      case 'WALK':
        return ActivityType.walk;
      case 'STABILIZATION_JUMP':
        return ActivityType.stabilizationJump;
      default:
        return ActivityType.balance; // Default
    }
  }

  /// Human-readable display name
  String get displayName {
    switch (this) {
      case ActivityType.balance:
        return 'Balance';
      case ActivityType.walk:
        return 'Walk';
      case ActivityType.stabilizationJump:
        return 'Stabilization Jump';
    }
  }

  /// Short description for UI
  String get description {
    switch (this) {
      case ActivityType.balance:
        return 'Standing balance exercises';
      case ActivityType.walk:
        return 'Gait and walking exercises';
      case ActivityType.stabilizationJump:
        return 'Jump and stabilize exercises';
    }
  }
}
