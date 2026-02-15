import 'dart:io';
import 'package:path_provider/path_provider.dart';
import 'package:share_plus/share_plus.dart';
import 'package:flutter/material.dart';

/// Helper class for exporting and sharing files
class FileExportHelper {
  /// Export data to a CSV file and share it
  static Future<void> exportAndShareCSV({
    required String data,
    required String fileName,
    required BuildContext context,
    String? subject,
  }) async {
    try {
      // Get temporary directory
      final tempDir = await getTemporaryDirectory();
      
      // Create file with timestamp
      final timestamp = DateTime.now().millisecondsSinceEpoch;
      final file = File('${tempDir.path}/${fileName}_$timestamp.csv');
      
      // Write data to file
      await file.writeAsString(data);
      
      // Share the file
      final result = await Share.shareXFiles(
        [XFile(file.path)],
        subject: subject ?? 'VestiCore Data Export',
      );
      
      // Show success message if shared
      if (result.status == ShareResultStatus.success && context.mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          const SnackBar(
            content: Text('Data exported successfully'),
            duration: Duration(seconds: 2),
          ),
        );
      }
      
      // Clean up temp file after a delay
      Future.delayed(const Duration(minutes: 5), () {
        if (file.existsSync()) {
          file.deleteSync();
        }
      });
    } catch (e) {
      // Show error message
      if (context.mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Export failed: $e'),
            backgroundColor: Colors.red,
            duration: const Duration(seconds: 3),
          ),
        );
      }
    }
  }
  
  /// Export multiple CSV files as a batch
  static Future<void> exportAndShareMultipleCSV({
    required Map<String, String> files, // filename -> data
    required BuildContext context,
    String? subject,
  }) async {
    try {
      // Get temporary directory
      final tempDir = await getTemporaryDirectory();
      final timestamp = DateTime.now().millisecondsSinceEpoch;
      
      // Create all files
      final xFiles = <XFile>[];
      final createdFiles = <File>[];
      
      for (final entry in files.entries) {
        final file = File('${tempDir.path}/${entry.key}_$timestamp.csv');
        await file.writeAsString(entry.value);
        xFiles.add(XFile(file.path));
        createdFiles.add(file);
      }
      
      // Share all files
      final result = await Share.shareXFiles(
        xFiles,
        subject: subject ?? 'VestiCore Data Export',
      );
      
      // Show success message if shared
      if (result.status == ShareResultStatus.success && context.mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Exported ${files.length} files successfully'),
            duration: const Duration(seconds: 2),
          ),
        );
      }
      
      // Clean up temp files after a delay
      Future.delayed(const Duration(minutes: 5), () {
        for (final file in createdFiles) {
          if (file.existsSync()) {
            file.deleteSync();
          }
        }
      });
    } catch (e) {
      // Show error message
      if (context.mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Export failed: $e'),
            backgroundColor: Colors.red,
            duration: const Duration(seconds: 3),
          ),
        );
      }
    }
  }
}