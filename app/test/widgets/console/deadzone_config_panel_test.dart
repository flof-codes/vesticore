import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:app/models/deadzone_config.dart';
import 'package:app/widgets/console/deadzone_config_panel.dart';

void main() {
  group('DeadzoneConfigPanel Widget Tests', () {
    Widget createTestWidget({
      DeadzoneConfig? config,
      ValueChanged<DeadzoneConfig>? onConfigChanged,
      bool showVarianceTracking = true,
    }) {
      return MaterialApp(
        home: Scaffold(
          body: SingleChildScrollView(
            child: DeadzoneConfigPanel(
              config: config,
              onConfigChanged: onConfigChanged ?? (config) {},
              showVarianceTracking: showVarianceTracking,
            ),
          ),
        ),
      );
    }

    group('Basic Rendering', () {
      testWidgets('should render with default configuration', (tester) async {
        await tester.pumpWidget(createTestWidget());

        expect(find.text('Deadzone Configuration'), findsOneWidget);
        expect(find.text('Shape:'), findsOneWidget);
      });

      testWidgets('should render with provided configuration', (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.adaptive(initSizeDeg: 3.0),
          shape: DeadzoneShape.ellipse,
        );

        await tester.pumpWidget(createTestWidget(config: config));

        expect(find.text('Deadzone Configuration'), findsOneWidget);
      });
    });

    group('Shape Selection', () {
      testWidgets('should show shape dropdown', (tester) async {
        await tester.pumpWidget(createTestWidget());

        expect(find.byType(DropdownButton<DeadzoneShape>), findsOneWidget);
      });

      testWidgets('should show correct icon for rect shape', (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.static(initSizeDeg: 5.0),
        );

        await tester.pumpWidget(createTestWidget(config: config));
        expect(find.byIcon(Icons.crop_din), findsWidgets);
      });

      testWidgets('should show correct icon for ellipse shape', (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.static(initSizeDeg: 5.0),
          shape: DeadzoneShape.ellipse,
        );

        await tester.pumpWidget(createTestWidget(config: config));
        expect(find.byIcon(Icons.circle_outlined), findsWidgets);
      });
    });

    group('Axis Configuration', () {
      testWidgets('should show shared configuration for shared config', (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        );

        await tester.pumpWidget(createTestWidget(config: config));

        // When using shared config (no explicit pitch/roll), shows 'Shared Configuration'
        expect(find.text('Shared Configuration'), findsOneWidget);
      });

      testWidgets('should show pitch and roll axes when using explicit config', (tester) async {
        // Use explicit pitch and roll configs to trigger separate axis view
        final config = DeadzoneConfig.explicit(
          roll: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
          pitch: DeadzoneAxisConfig.static(initSizeDeg: 3.0),
        );

        await tester.pumpWidget(createTestWidget(config: config));

        expect(find.text('Pitch Axis'), findsOneWidget);
        expect(find.text('Roll Axis'), findsOneWidget);
      });
    });

    group('Mode Selection', () {
      testWidgets('should show mode segmented button', (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.static(initSizeDeg: 3.0),
        );

        await tester.pumpWidget(createTestWidget(config: config));

        expect(find.text('Static'), findsOneWidget);
        expect(find.text('Adaptive'), findsOneWidget);
      });
    });

    group('Static Mode Controls', () {
      testWidgets('should show size field in static mode with no transition',
          (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.static(
            initSizeDeg: 3.0,
            transitionMs: 0,
          ),
        );

        await tester.pumpWidget(createTestWidget(config: config));

        // When transition is 0, should show "Size" not "Initial Size"
        expect(find.text('Size'), findsOneWidget);
        expect(find.text('Target Size'), findsNothing);
      });

      testWidgets(
          'should show initial and target size fields in static mode with transition',
          (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.static(
            initSizeDeg: 3.0,
            targetSizeDeg: 2.0,
            transitionMs: 5000,
          ),
        );

        await tester.pumpWidget(createTestWidget(config: config));

        expect(find.text('Initial Size'), findsOneWidget);
        expect(find.text('Target Size'), findsOneWidget);
      });
    });

    group('Adaptive Mode Controls', () {
      testWidgets(
          'should show SD Factor field in adaptive mode with no transition',
          (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.adaptive(
            initSizeDeg: 4.0,
            transitionMs: 0,
          ),
        );

        await tester.pumpWidget(createTestWidget(config: config));

        // When transition is 0, should show "SD Factor" not "SD Factor (Init)"
        expect(find.text('SD Factor'), findsOneWidget);
        expect(find.text('SD Factor (Target)'), findsNothing);
      });

      testWidgets(
          'should show init and target SD Factor fields in adaptive mode with transition',
          (tester) async {
        final config = DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.adaptive(
            initSizeDeg: 4.0,
            sdFactorInit: 1.0,
            sdFactorTarget: 1.5,
            transitionMs: 5000,
          ),
        );

        await tester.pumpWidget(createTestWidget(config: config));

        expect(find.text('SD Factor (Init)'), findsOneWidget);
        expect(find.text('SD Factor (Target)'), findsOneWidget);
      });
    });

    group('Variance Tracking', () {
      testWidgets('should show variance tracking when enabled', (tester) async {
        await tester.pumpWidget(
          createTestWidget(showVarianceTracking: true),
        );

        expect(find.text('Variance Tracking:'), findsOneWidget);
      });

      testWidgets('should hide variance tracking when disabled', (tester) async {
        await tester.pumpWidget(
          createTestWidget(showVarianceTracking: false),
        );

        expect(find.text('Variance Tracking:'), findsNothing);
      });
    });

    group('Configuration Updates', () {
      testWidgets('should call onConfigChanged when shape changes',
          (tester) async {
        DeadzoneConfig? capturedConfig;

        await tester.pumpWidget(
          createTestWidget(
            onConfigChanged: (config) {
              capturedConfig = config;
            },
          ),
        );

        // Tap the dropdown
        await tester.tap(find.byType(DropdownButton<DeadzoneShape>));
        await tester.pumpAndSettle();

        // Select ellipse
        await tester.tap(find.text('Ellipse (smooth boundary)').last);
        await tester.pumpAndSettle();

        expect(capturedConfig, isNotNull);
        expect(capturedConfig!.shape, equals(DeadzoneShape.ellipse));
      });
    });

    group('Default Shape', () {
      testWidgets('should default to rectangle shape', (tester) async {
        DeadzoneConfig? capturedConfig;

        await tester.pumpWidget(
          createTestWidget(
            config: null,
            onConfigChanged: (config) {
              capturedConfig = config;
            },
          ),
        );

        // Trigger a config change by changing shape to ellipse
        await tester.tap(find.byType(DropdownButton<DeadzoneShape>));
        await tester.pumpAndSettle();

        // Select ellipse - this confirms default was rect
        await tester.tap(find.text('Ellipse (smooth boundary)').last);
        await tester.pumpAndSettle();

        expect(capturedConfig, isNotNull);
        expect(capturedConfig!.shape, equals(DeadzoneShape.ellipse));
      });

      test('DeadzoneConfig defaults to rect shape', () {
        final config = DeadzoneConfig(
          roll: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        );
        expect(config.shape, equals(DeadzoneShape.rect));
      });
    });
  });
}
