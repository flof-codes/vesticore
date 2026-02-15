import 'package:flutter/material.dart';
import '../config/app_config.dart';
import '../services/data_upload_service.dart';

/// Contains all dialog widgets used in MainScreen
class MainScreenDialogs {
  
  static void showHelpDialog(BuildContext context) {
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Console Commands'),
        content: const SingleChildScrollView(
          child: Text(
            'Available Commands:\n\n'
            'c - Calibrate IMU sensors\n'
            'i - System information\n'
            't - Start recording (10 seconds)\n'
            'm - Mixed feedback exercise\n'
            'j - JSON exercise (configurable)\n'
            's - Stop current operation\n'
            'h - Set home position\n'
            'r - Reset system\n'
            'p - Print status\n'
            'd - Adjust deadzone\n\n'
            'Note: Live orientation display is only available\n'
            'during exercises with live tracking enabled.\n\n'
            'You can also send raw commands by typing them directly.',
          ),
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(context),
            child: const Text('Close'),
          ),
        ],
      ),
    );
  }
  
  static void showServerSettingsDialog({
    required BuildContext context,
    required DataUploadService uploadService,
    required Function(String) onMessage,
  }) {
    final serverUrlController = TextEditingController(
      text: uploadService.serverUrl,
    );

    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Server Settings'),
        content: Column(
          mainAxisSize: MainAxisSize.min,
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text('Server URL:'),
            const SizedBox(height: 8),
            TextField(
              controller: serverUrlController,
              decoration: InputDecoration(
                hintText: AppConfig.serverUrl,
                border: const OutlineInputBorder(),
              ),
            ),
            const SizedBox(height: 16),
            ElevatedButton(
              onPressed: () async {
                final testUrl = serverUrlController.text.trim();
                if (testUrl.isNotEmpty) {
                  final scaffoldMessenger = ScaffoldMessenger.of(context);
                  uploadService.setServerUrl(testUrl);
                  final isReachable = await uploadService.testConnection();

                  if (context.mounted) {
                    scaffoldMessenger.showSnackBar(
                      SnackBar(
                        content: Text(
                          isReachable
                              ? 'Server connection successful!'
                              : 'Server not reachable',
                        ),
                        backgroundColor: isReachable
                            ? Colors.green
                            : Colors.red,
                      ),
                    );
                  }
                }
              },
              child: const Text('Test Connection'),
            ),
          ],
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(context),
            child: const Text('Cancel'),
          ),
          ElevatedButton(
            onPressed: () {
              final newUrl = serverUrlController.text.trim();
              if (newUrl.isNotEmpty) {
                uploadService.setServerUrl(newUrl);
                onMessage('[SYSTEM] Server URL updated: $newUrl');
              }
              Navigator.pop(context);
            },
            child: const Text('Save'),
          ),
        ],
      ),
    );
  }
}