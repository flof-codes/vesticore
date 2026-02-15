import 'package:flutter/material.dart';
import 'rest_block.dart';

/// Framework default rest block implementation
/// Features: Circular progress, smooth animations, clean white background
/// The standard rest block used throughout the program framework
class FrameworkRestBlock extends RestBlock {
  const FrameworkRestBlock({
    super.key,
    required super.id,
    required super.title,
    required super.config,
    super.onSkip,
  });

  @override
  Widget buildRestUI(BuildContext context, RestBlockState state) {
    return _FrameworkRestBlockContent(state: state);
  }
}

class _FrameworkRestBlockContent extends StatefulWidget {
  final RestBlockState state;

  const _FrameworkRestBlockContent({required this.state});

  @override
  State<_FrameworkRestBlockContent> createState() => _FrameworkRestBlockContentState();
}

class _FrameworkRestBlockContentState extends State<_FrameworkRestBlockContent>
    with TickerProviderStateMixin {
  late AnimationController _fadeController;
  
  @override
  void initState() {
    super.initState();
    
    // Fade animation for entrance
    _fadeController = AnimationController(
      duration: const Duration(milliseconds: 600),
      vsync: this,
    )..forward();
  }

  @override
  void dispose() {
    _fadeController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final state = widget.state;

    return FadeTransition(
      opacity: _fadeController,
      child: Container(
        width: double.infinity,
        height: double.infinity,
        color: Colors.white,
        child: SafeArea(
          child: Padding(
            padding: const EdgeInsets.all(32.0),
            child: Center(
              child: SingleChildScrollView(
                child: Column(
                  mainAxisAlignment: MainAxisAlignment.center,
                  crossAxisAlignment: CrossAxisAlignment.center,
                  children: [
                // Static icon (no animation or background)
                if (state.config.icon != null) ...[
                  Icon(
                    state.config.icon,
                    size: 48,
                    color: state.config.accentColor,
                  ),
                  const SizedBox(height: 24),
                ],

                // Title with slide animation
                SlideTransition(
                  position: Tween<Offset>(
                    begin: const Offset(0, 0.2),
                    end: Offset.zero,
                  ).animate(CurvedAnimation(
                    parent: _fadeController,
                    curve: Curves.easeOut,
                  )),
                  child: Text(
                    state.config.title,
                    style: const TextStyle(
                      fontSize: 24,
                      fontWeight: FontWeight.bold,
                      color: Colors.black87,
                    ),
                    textAlign: TextAlign.center,
                  ),
                ),
                
                const SizedBox(height: 24),

                // Info lines with staggered animation
                if (state.config.infoLines.isNotEmpty) ...[
                  ...state.config.infoLines.asMap().entries.map((entry) {
                    final index = entry.key;
                    final line = entry.value;
                    return SlideTransition(
                      position: Tween<Offset>(
                        begin: const Offset(-0.3, 0),
                        end: Offset.zero,
                      ).animate(CurvedAnimation(
                        parent: _fadeController,
                        curve: Interval(
                          0.2 + (index * 0.1),
                          0.6 + (index * 0.1),
                          curve: Curves.easeOut,
                        ),
                      )),
                      child: Padding(
                        padding: const EdgeInsets.symmetric(vertical: 4.0),
                        child: Text(
                          line,
                          style: const TextStyle(
                            fontSize: 16,
                            fontWeight: FontWeight.w500,
                            color: Colors.black54,
                          ),
                          textAlign: TextAlign.center,
                        ),
                      ),
                    );
                  }),
                  const SizedBox(height: 32),
                ],

                // Circular progress with timer in center
                SizedBox(
                  width: 250,
                  height: 250,
                  child: Stack(
                    alignment: Alignment.center,
                    children: [
                      // Background circle
                      Container(
                        width: 250,
                        height: 250,
                        decoration: BoxDecoration(
                          shape: BoxShape.circle,
                          color: Colors.white,
                          boxShadow: [
                            BoxShadow(
                              color: state.config.accentColor.withValues(alpha: 0.2),
                              blurRadius: 20,
                              spreadRadius: 8,
                            ),
                          ],
                        ),
                      ),
                      
                      // Circular progress indicator
                      SizedBox(
                        width: 220,
                        height: 220,
                        child: CircularProgressIndicator(
                          value: state.progress,
                          strokeWidth: 12,
                          backgroundColor: Colors.grey[200],
                          valueColor: AlwaysStoppedAnimation<Color>(
                            state.config.accentColor,
                          ),
                        ),
                      ),
                      
                      // Timer text (no animation)
                      Column(
                        mainAxisSize: MainAxisSize.min,
                        children: [
                          Text(
                            state.formattedTime,
                            style: TextStyle(
                              fontSize: 40,
                              fontWeight: FontWeight.bold,
                              color: state.config.accentColor,
                              fontFamily: 'monospace',
                              letterSpacing: 2.0,
                            ),
                            textAlign: TextAlign.center,
                          ),
                          const SizedBox(height: 4),
                          Text(
                            'remaining',
                            style: TextStyle(
                              fontSize: 14,
                              color: Colors.grey[600],
                              fontWeight: FontWeight.w500,
                            ),
                          ),
                        ],
                      ),
                      
                      // Progress percentage
                      Positioned(
                        bottom: 20,
                        child: Container(
                          padding: const EdgeInsets.symmetric(
                            horizontal: 12,
                            vertical: 4,
                          ),
                          decoration: BoxDecoration(
                            color: state.config.accentColor.withValues(alpha: 0.1),
                            borderRadius: BorderRadius.circular(12),
                          ),
                          child: Text(
                            '${(state.progress * 100).round()}%',
                            style: TextStyle(
                              fontSize: 12,
                              fontWeight: FontWeight.bold,
                              color: state.config.accentColor,
                            ),
                          ),
                        ),
                      ),
                    ],
                  ),
                ),

                const SizedBox(height: 32),

                // Instruction text with background
                if (state.config.instructionText != null) ...[
                  Container(
                    padding: const EdgeInsets.all(16),
                    decoration: BoxDecoration(
                      color: Colors.white.withValues(alpha: 0.8),
                      borderRadius: BorderRadius.circular(12),
                      border: Border.all(
                        color: state.config.accentColor.withValues(alpha: 0.2),
                      ),
                    ),
                    child: Text(
                      state.config.instructionText!,
                      style: TextStyle(
                        fontSize: 16,
                        color: state.config.accentColor.withValues(alpha: 0.8),
                        fontWeight: FontWeight.w500,
                      ),
                      textAlign: TextAlign.center,
                    ),
                  ),
                  const SizedBox(height: 24),
                ],

                // Enhanced skip button
                if (state.onSkip != null) ...[
                  Container(
                    constraints: const BoxConstraints(maxWidth: 300),
                    decoration: BoxDecoration(
                      borderRadius: BorderRadius.circular(20),
                      gradient: LinearGradient(
                        colors: [
                          state.config.accentColor,
                          state.config.accentColor.withValues(alpha: 0.8),
                        ],
                      ),
                      boxShadow: [
                        BoxShadow(
                          color: state.config.accentColor.withValues(alpha: 0.3),
                          blurRadius: 12,
                          offset: const Offset(0, 6),
                        ),
                      ],
                    ),
                    child: ElevatedButton.icon(
                      onPressed: state.onSkip,
                      icon: const Icon(Icons.fast_forward, size: 24),
                      label: Text(
                        state.config.skipButtonText,
                        style: const TextStyle(fontSize: 16, fontWeight: FontWeight.w600),
                      ),
                      style: ElevatedButton.styleFrom(
                        backgroundColor: Colors.transparent,
                        foregroundColor: Colors.white,
                        padding: const EdgeInsets.symmetric(
                          horizontal: 40,
                          vertical: 20,
                        ),
                        shape: RoundedRectangleBorder(
                          borderRadius: BorderRadius.circular(20),
                        ),
                        elevation: 0,
                      ),
                    ),
                  ),
                ],
                  ],
                ),
              ),
            ),
          ),
        ),
      ),
    );
  }
}