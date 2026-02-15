import 'dart:async';
import 'package:flutter/material.dart';

/// A mixin that provides automatic stream subscription management for StatefulWidgets.
/// 
/// This mixin handles the common pattern of:
/// - Setting up stream subscriptions with automatic mounted checks
/// - Automatically cancelling all subscriptions when the widget is disposed
/// - Preventing memory leaks and common subscription management errors
/// 
/// Usage:
/// ```dart
/// class _MyWidgetState extends State<MyWidget> with StreamMixin {
///   @override
///   void initState() {
///     super.initState();
///     
///     // Instead of manual subscription management:
///     listenToStream(myService.dataStream, (data) {
///       // Handle data - mounted check is automatic
///       setState(() {
///         // Update UI
///       });
///     });
///   }
///   
///   // No need to override dispose() - automatic cleanup
/// }
/// ```
mixin StreamMixin<T extends StatefulWidget> on State<T> {
  final List<StreamSubscription> _subscriptions = [];

  /// Subscribes to a stream with automatic lifecycle management.
  /// 
  /// The [onData] callback will only be called if the widget is still mounted.
  /// The subscription will be automatically cancelled when the widget is disposed.
  /// 
  /// Parameters:
  /// - [stream]: The stream to listen to
  /// - [onData]: Callback function to handle stream data
  /// - [onError]: Optional error handler
  /// - [onDone]: Optional completion handler
  void listenToStream<K>(
    Stream<K> stream,
    void Function(K) onData, {
    Function? onError,
    void Function()? onDone,
  }) {
    final subscription = stream.listen(
      (data) {
        if (mounted) {
          onData(data);
        }
      },
      onError: onError != null
          ? (error) {
              if (mounted) {
                onError(error);
              }
            }
          : null,
      onDone: onDone != null
          ? () {
              if (mounted) {
                onDone();
              }
            }
          : null,
    );
    
    _subscriptions.add(subscription);
  }

  /// Manually cancel a specific subscription.
  /// 
  /// This is useful in rare cases where you need to stop listening to a stream
  /// before the widget is disposed. In most cases, automatic disposal is sufficient.
  void cancelSubscription(StreamSubscription subscription) {
    subscription.cancel();
    _subscriptions.remove(subscription);
  }

  /// Cancel all active subscriptions.
  /// 
  /// This is automatically called in dispose(), but can be called manually
  /// if you need to reset all subscriptions while keeping the widget alive.
  void cancelAllSubscriptions() {
    for (final subscription in _subscriptions) {
      subscription.cancel();
    }
    _subscriptions.clear();
  }

  /// Returns the number of active subscriptions.
  /// 
  /// Useful for debugging subscription leaks.
  int get activeSubscriptionCount => _subscriptions.length;

  @override
  void dispose() {
    // Cancel all subscriptions to prevent memory leaks
    cancelAllSubscriptions();
    super.dispose();
  }
}