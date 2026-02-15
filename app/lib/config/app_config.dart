/// Application configuration settings
/// Uses compile-time constants from --dart-define or --dart-define-from-file
class AppConfig {
  /// Private constructor to prevent instantiation
  AppConfig._();

  /// Server URL configuration
  /// Can be overridden at compile time using --dart-define=SERVER_URL=...
  /// or --dart-define-from-file=config/dev.json
  static const String serverUrl = String.fromEnvironment(
    'SERVER_URL',
    defaultValue: 'http://localhost:3000',
  );

  /// Environment configuration
  /// Options: development, staging, production
  static const String environment = String.fromEnvironment(
    'ENVIRONMENT',
    defaultValue: 'development',
  );

  /// Helper getters for environment checks
  static bool get isDevelopment => environment == 'development';
  static bool get isStaging => environment == 'staging';
  static bool get isProduction => environment == 'production';

  /// Get normalized server URL (removes trailing slash if present)
  static String get normalizedServerUrl {
    return serverUrl.endsWith('/') 
        ? serverUrl.substring(0, serverUrl.length - 1) 
        : serverUrl;
  }

  /// Get API base URL as Uri for convenience
  static Uri get apiBaseUri => Uri.parse(normalizedServerUrl);
}