/// Controls who can see and execute an exercise or program.
///
/// See docs/vision.md for detailed visibility mode descriptions.
enum VisibilityMode {
  /// Everyone can see and execute
  public,

  /// Only creator can see
  private,

  /// Creator + specific users listed in sharedWithUserIds
  shared,

  /// Creator + all users managed by creator (dynamic lookup)
  sharedCreatorUsers;

  /// Convert to JSON-compatible string (matches API format)
  String toJson() {
    switch (this) {
      case VisibilityMode.public:
        return 'PUBLIC';
      case VisibilityMode.private:
        return 'PRIVATE';
      case VisibilityMode.shared:
        return 'SHARED';
      case VisibilityMode.sharedCreatorUsers:
        return 'SHARED_CREATOR_USERS';
    }
  }

  /// Parse from JSON string
  static VisibilityMode fromJson(String value) {
    switch (value.toUpperCase()) {
      case 'PUBLIC':
        return VisibilityMode.public;
      case 'PRIVATE':
        return VisibilityMode.private;
      case 'SHARED':
        return VisibilityMode.shared;
      case 'SHARED_CREATOR_USERS':
        return VisibilityMode.sharedCreatorUsers;
      default:
        return VisibilityMode.private; // Default to private for safety
    }
  }

  /// Human-readable display name
  String get displayName {
    switch (this) {
      case VisibilityMode.public:
        return 'Public';
      case VisibilityMode.private:
        return 'Private';
      case VisibilityMode.shared:
        return 'Shared with specific users';
      case VisibilityMode.sharedCreatorUsers:
        return 'Shared with my users';
    }
  }

  /// Short description for UI
  String get description {
    switch (this) {
      case VisibilityMode.public:
        return 'Everyone can see and execute';
      case VisibilityMode.private:
        return 'Only you can see';
      case VisibilityMode.shared:
        return 'Only selected users can access';
      case VisibilityMode.sharedCreatorUsers:
        return 'All users you manage can access';
    }
  }
}
