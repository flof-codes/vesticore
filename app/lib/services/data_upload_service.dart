import 'package:http/http.dart' as http;
import '../config/app_config.dart';
import 'debug_service.dart';

class DataUploadService {
  String _serverUrl = AppConfig.serverUrl;

  String get serverUrl => _serverUrl;

  void setServerUrl(String url) {
    _serverUrl = url.endsWith('/') ? url.substring(0, url.length - 1) : url;
  }

  Future<bool> testConnection() async {
    try {
      final response = await http
          .get(
            Uri.parse('$_serverUrl/api/health'),
            headers: {'Content-Type': 'application/json'},
          )
          .timeout(const Duration(seconds: 5));

      return response.statusCode == 200;
    } catch (e) {
      debugService.error('Server connection test failed: $e', category: DebugService.session);
      return false;
    }
  }
}
