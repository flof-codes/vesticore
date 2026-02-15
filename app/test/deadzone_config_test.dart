import 'package:flutter_test/flutter_test.dart';
import 'package:app/models/deadzone_config.dart';

void main() {
  group('DeadzoneMode', () {
    test('should have correct string values', () {
      expect(DeadzoneMode.static.value, 'static');
      expect(DeadzoneMode.adaptive.value, 'adaptive');
    });

    test('should create from string values', () {
      expect(DeadzoneMode.fromString('static'), DeadzoneMode.static);
      expect(DeadzoneMode.fromString('adaptive'), DeadzoneMode.adaptive);
    });

    test('should throw for invalid string', () {
      expect(
        () => DeadzoneMode.fromString('unknown'),
        throwsA(isA<ArgumentError>()),
      );
    });
  });

  group('DeadzoneVarianceTracking', () {
    test('should have correct string values', () {
      expect(DeadzoneVarianceTracking.perExercise.value, 'per_exercise');
      expect(DeadzoneVarianceTracking.perSegment.value, 'per_segment');
      expect(
        DeadzoneVarianceTracking.perMetronomePhase.value,
        'per_metronome_phase',
      );
    });

    test('should create from string values', () {
      expect(
        DeadzoneVarianceTracking.fromString('per_exercise'),
        DeadzoneVarianceTracking.perExercise,
      );
      expect(
        DeadzoneVarianceTracking.fromString('per_segment'),
        DeadzoneVarianceTracking.perSegment,
      );
      expect(
        DeadzoneVarianceTracking.fromString('per_metronome_phase'),
        DeadzoneVarianceTracking.perMetronomePhase,
      );
    });

    test('should throw for invalid string', () {
      expect(
        () => DeadzoneVarianceTracking.fromString('unknown'),
        throwsA(isA<ArgumentError>()),
      );
    });
  });

  group('DeadzoneShape', () {
    test('should have correct string values', () {
      expect(DeadzoneShape.rect.value, 'rect');
      expect(DeadzoneShape.ellipse.value, 'ellipse');
    });

    test('should create from string values', () {
      expect(DeadzoneShape.fromString('rect'), DeadzoneShape.rect);
      expect(DeadzoneShape.fromString('ellipse'), DeadzoneShape.ellipse);
    });

    test('should throw for invalid string', () {
      expect(
        () => DeadzoneShape.fromString('unknown'),
        throwsA(isA<ArgumentError>()),
      );
    });
  });

  group('TransitionValue', () {
    test('should create with init only', () {
      const value = TransitionValue(init: 5.0);
      expect(value.init, 5.0);
      expect(value.target, null);
      expect(value.effectiveTarget, 5.0);
    });

    test('should create with init and target', () {
      const value = TransitionValue(init: 5.0, target: 10.0);
      expect(value.init, 5.0);
      expect(value.target, 10.0);
      expect(value.effectiveTarget, 10.0);
    });

    test('should serialize to JSON correctly', () {
      const withTarget = TransitionValue(init: 5.0, target: 10.0);
      final json1 = withTarget.toJson();
      expect(json1['init'], 5.0);
      expect(json1['target'], 10.0);

      const withoutTarget = TransitionValue(init: 5.0);
      final json2 = withoutTarget.toJson();
      expect(json2['init'], 5.0);
      expect(json2.containsKey('target'), false);
    });

    test('should deserialize from JSON correctly', () {
      final json1 = {'init': 5.0, 'target': 10.0};
      final value1 = TransitionValue.fromJson(json1);
      expect(value1.init, 5.0);
      expect(value1.target, 10.0);

      final json2 = {'init': 5.0};
      final value2 = TransitionValue.fromJson(json2);
      expect(value2.init, 5.0);
      expect(value2.target, null);
    });
  });

  group('BoundsConfig', () {
    test('should create with min and max', () {
      const bounds = BoundsConfig(min: 0.5, max: 10.0);
      expect(bounds.min, 0.5);
      expect(bounds.max, 10.0);
    });

    test('should serialize to JSON correctly', () {
      const bounds = BoundsConfig(min: 0.5, max: 10.0);
      final json = bounds.toJson();
      expect(json['min'], 0.5);
      expect(json['max'], 10.0);
    });

    test('should deserialize from JSON correctly', () {
      final json = {'min': 0.5, 'max': 10.0};
      final bounds = BoundsConfig.fromJson(json);
      expect(bounds.min, 0.5);
      expect(bounds.max, 10.0);
    });

    test('should use defaults for missing values', () {
      final json = <String, dynamic>{};
      final bounds = BoundsConfig.fromJson(json);
      expect(bounds.min, 0.1);
      expect(bounds.max, 25.0);
    });
  });

  group('StaticDeadzoneConfig', () {
    test('should create with size transition', () {
      const config = StaticDeadzoneConfig(
        sizeDeg: TransitionValue(init: 3.0, target: 5.0),
      );
      expect(config.sizeDeg.init, 3.0);
      expect(config.sizeDeg.effectiveTarget, 5.0);
    });

    test('should serialize to JSON correctly', () {
      const config = StaticDeadzoneConfig(
        sizeDeg: TransitionValue(init: 3.0, target: 5.0),
      );
      final json = config.toJson();
      expect(json['size_deg']['init'], 3.0);
      expect(json['size_deg']['target'], 5.0);
    });

    test('should deserialize from JSON correctly', () {
      final json = {
        'size_deg': {'init': 3.0, 'target': 5.0},
      };
      final config = StaticDeadzoneConfig.fromJson(json);
      expect(config.sizeDeg.init, 3.0);
      expect(config.sizeDeg.effectiveTarget, 5.0);
    });
  });

  group('AdaptiveDeadzoneConfig', () {
    test('should create with all parameters', () {
      const config = AdaptiveDeadzoneConfig(
        initSizeDeg: 4.0,
        sdFactor: TransitionValue(init: 1.0, target: 1.5),
        emaTcMs: TransitionValue(init: 100, target: 2000),
        sizeBoundsDeg: BoundsConfig(min: 0.5, max: 10.0),
      );

      expect(config.initSizeDeg, 4.0);
      expect(config.sdFactor.init, 1.0);
      expect(config.sdFactor.effectiveTarget, 1.5);
      expect(config.emaTcMs.init, 100);
      expect(config.emaTcMs.effectiveTarget, 2000);
      expect(config.sizeBoundsDeg.min, 0.5);
      expect(config.sizeBoundsDeg.max, 10.0);
    });

    test('should serialize to JSON correctly', () {
      const config = AdaptiveDeadzoneConfig(
        initSizeDeg: 4.0,
        sdFactor: TransitionValue(init: 1.0, target: 1.5),
        emaTcMs: TransitionValue(init: 100, target: 2000),
        sizeBoundsDeg: BoundsConfig(min: 0.5, max: 10.0),
      );

      final json = config.toJson();
      expect(json['init_size_deg'], 4.0);
      expect(json['sd_factor']['init'], 1.0);
      expect(json['sd_factor']['target'], 1.5);
      expect(json['ema_tc_ms']['init'], 100);
      expect(json['ema_tc_ms']['target'], 2000);
      expect(json['size_bounds_deg']['min'], 0.5);
      expect(json['size_bounds_deg']['max'], 10.0);
    });

    test('should deserialize from JSON correctly', () {
      final json = {
        'init_size_deg': 4.0,
        'sd_factor': {'init': 1.0, 'target': 1.5},
        'ema_tc_ms': {'init': 100, 'target': 2000},
        'size_bounds_deg': {'min': 0.5, 'max': 10.0},
      };

      final config = AdaptiveDeadzoneConfig.fromJson(json);
      expect(config.initSizeDeg, 4.0);
      expect(config.sdFactor.init, 1.0);
      expect(config.sdFactor.effectiveTarget, 1.5);
      expect(config.emaTcMs.init, 100);
      expect(config.emaTcMs.effectiveTarget, 2000);
      expect(config.sizeBoundsDeg.min, 0.5);
      expect(config.sizeBoundsDeg.max, 10.0);
    });
  });

  group('DeadzoneAxisConfig', () {
    test('should create static config with named constructor', () {
      final config = DeadzoneAxisConfig.static(
        initSizeDeg: 3.0,
        targetSizeDeg: 5.0,
        transitionMs: 1000,
      );

      expect(config.mode, DeadzoneMode.static);
      expect(config.transitionMs, 1000);
      expect(config.staticConfig, isNotNull);
      expect(config.staticConfig!.sizeDeg.init, 3.0);
      expect(config.staticConfig!.sizeDeg.effectiveTarget, 5.0);
      expect(config.adaptiveConfig, isNull);
    });

    test('should create adaptive config with named constructor', () {
      final config = DeadzoneAxisConfig.adaptive(
        initSizeDeg: 4.0,
        sdFactorInit: 1.0,
        sdFactorTarget: 1.5,
        emaTcMsInit: 100,
        emaTcMsTarget: 2000,
        sizeBoundsMin: 0.5,
        sizeBoundsMax: 10.0,
        transitionMs: 2000,
      );

      expect(config.mode, DeadzoneMode.adaptive);
      expect(config.transitionMs, 2000);
      expect(config.adaptiveConfig, isNotNull);
      expect(config.adaptiveConfig!.initSizeDeg, 4.0);
      expect(config.adaptiveConfig!.sdFactor.init, 1.0);
      expect(config.adaptiveConfig!.sdFactor.effectiveTarget, 1.5);
      expect(config.adaptiveConfig!.emaTcMs.init, 100);
      expect(config.adaptiveConfig!.emaTcMs.effectiveTarget, 2000);
      expect(config.staticConfig, isNull);
    });

    test('should serialize static config to JSON correctly', () {
      final config = DeadzoneAxisConfig.static(
        initSizeDeg: 3.0,
        targetSizeDeg: 5.0,
        transitionMs: 1000,
      );

      final json = config.toJson();
      expect(json['mode'], 'static');
      expect(json['transition_ms'], 1000);
      expect(json['static']['size_deg']['init'], 3.0);
      expect(json['static']['size_deg']['target'], 5.0);
      expect(json.containsKey('adaptive'), false);
    });

    test('should serialize adaptive config to JSON correctly', () {
      final config = DeadzoneAxisConfig.adaptive(
        initSizeDeg: 4.0,
        sdFactorInit: 1.0,
        emaTcMsInit: 100,
        transitionMs: 2000,
      );

      final json = config.toJson();
      expect(json['mode'], 'adaptive');
      expect(json['transition_ms'], 2000);
      expect(json['adaptive']['init_size_deg'], 4.0);
      expect(json['adaptive']['sd_factor']['init'], 1.0);
      expect(json['adaptive']['ema_tc_ms']['init'], 100);
      expect(json.containsKey('static'), false);
    });

    test('should deserialize from JSON correctly', () {
      final staticJson = {
        'mode': 'static',
        'transition_ms': 1000,
        'static': {
          'size_deg': {'init': 3.0, 'target': 5.0},
        },
      };

      final staticConfig = DeadzoneAxisConfig.fromJson(staticJson);
      expect(staticConfig.mode, DeadzoneMode.static);
      expect(staticConfig.transitionMs, 1000);
      expect(staticConfig.staticConfig!.sizeDeg.init, 3.0);

      final adaptiveJson = {
        'mode': 'adaptive',
        'transition_ms': 2000,
        'adaptive': {
          'init_size_deg': 4.0,
          'sd_factor': {'init': 1.0},
          'ema_tc_ms': {'init': 100},
          'size_bounds_deg': {'min': 0.1, 'max': 25.0},
        },
      };

      final adaptiveConfig = DeadzoneAxisConfig.fromJson(adaptiveJson);
      expect(adaptiveConfig.mode, DeadzoneMode.adaptive);
      expect(adaptiveConfig.transitionMs, 2000);
      expect(adaptiveConfig.adaptiveConfig!.initSizeDeg, 4.0);
    });

    test('should get initial deadzone size', () {
      final staticConfig = DeadzoneAxisConfig.static(initSizeDeg: 3.0);
      expect(staticConfig.initialSizeDeg, 3.0);

      final adaptiveConfig = DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0);
      expect(adaptiveConfig.initialSizeDeg, 4.0);
    });

    test('should validate configuration', () {
      final validStatic = DeadzoneAxisConfig.static(initSizeDeg: 5.0);
      expect(validStatic.isValid(), true);

      final validAdaptive = DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0);
      expect(validAdaptive.isValid(), true);
    });
  });

  group('DeadzoneConfig', () {
    test('should create rect config with shared axes', () {
      final config = DeadzoneConfig.pitchRoll(
        config: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        varianceTracking: DeadzoneVarianceTracking.perSegment,
      );

      expect(config.shape, DeadzoneShape.rect);
      expect(config.varianceTracking, DeadzoneVarianceTracking.perSegment);
      // Without explicit pitch, config goes to shared, so use effectiveRoll
      expect(config.effectiveRoll!.adaptiveConfig!.initSizeDeg, 4.0);
      expect(config.pitch, isNull); // No explicit pitch
      expect(config.shared, isNotNull); // Config is in shared
    });

    test('should create ellipse config with explicit axes', () {
      final config = DeadzoneConfig.explicit(
        roll: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        pitch: DeadzoneAxisConfig.adaptive(initSizeDeg: 3.0),
        shape: DeadzoneShape.ellipse,
        varianceTracking: DeadzoneVarianceTracking.perExercise,
      );

      expect(config.shape, DeadzoneShape.ellipse);
      expect(config.varianceTracking, DeadzoneVarianceTracking.perExercise);
      // With explicit pitch, both pitch and roll are set directly
      expect(config.roll!.adaptiveConfig!.initSizeDeg, 4.0);
      expect(config.pitch, isNotNull);
      expect(config.pitch!.adaptiveConfig!.initSizeDeg, 3.0);
    });

    test('should serialize shared config to JSON correctly', () {
      final config = DeadzoneConfig.pitchRoll(
        config: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        shape: DeadzoneShape.ellipse,
        varianceTracking: DeadzoneVarianceTracking.perSegment,
      );

      final json = config.toJson();
      expect(json['shape'], 'ellipse');
      expect(json['variance_tracking'], 'per_segment');
      // Without explicit pitch, config goes to shared
      expect(json['shared']['adaptive']['init_size_deg'], 4.0);
      expect(json.containsKey('pitch'), false);
      expect(json.containsKey('roll'), false);
    });

    test('should serialize with explicit pitch to JSON correctly', () {
      final config = DeadzoneConfig.explicit(
        roll: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        pitch: DeadzoneAxisConfig.adaptive(initSizeDeg: 3.0),
        shape: DeadzoneShape.ellipse,
      );

      final json = config.toJson();
      expect(json['shape'], 'ellipse');
      expect(json['roll']['adaptive']['init_size_deg'], 4.0);
      expect(json['pitch']['adaptive']['init_size_deg'], 3.0);
    });

    test('should deserialize from JSON with explicit roll correctly', () {
      final json = {
        'shape': 'ellipse',
        'variance_tracking': 'per_exercise',
        'roll': {
          'mode': 'adaptive',
          'adaptive': {
            'init_size_deg': 4.0,
            'sd_factor': {'init': 1.0},
            'ema_tc_ms': {'init': 5000},
            'size_bounds_deg': {'min': 0.1, 'max': 25.0},
          },
        },
      };

      final config = DeadzoneConfig.fromJson(json);
      expect(config.shape, DeadzoneShape.ellipse);
      expect(config.varianceTracking, DeadzoneVarianceTracking.perExercise);
      expect(config.roll!.adaptiveConfig!.initSizeDeg, 4.0);
      expect(config.pitch, isNull);
    });

    test('should deserialize with pitch from JSON correctly', () {
      final json = {
        'shape': 'rect',
        'roll': {
          'mode': 'adaptive',
          'adaptive': {
            'init_size_deg': 4.0,
            'sd_factor': {'init': 1.0},
            'ema_tc_ms': {'init': 5000},
            'size_bounds_deg': {'min': 0.1, 'max': 25.0},
          },
        },
        'pitch': {
          'mode': 'static',
          'static': {
            'size_deg': {'init': 3.0},
          },
        },
      };

      final config = DeadzoneConfig.fromJson(json);
      expect(config.shape, DeadzoneShape.rect);
      expect(config.roll!.adaptiveConfig!.initSizeDeg, 4.0);
      expect(config.pitch, isNotNull);
      expect(config.pitch!.staticConfig!.sizeDeg.init, 3.0);
    });

    test('should get effective pitch config', () {
      // Without explicit pitch - shared config applies to both axes
      final config1 = DeadzoneConfig.pitchRoll(
        config: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        shape: DeadzoneShape.ellipse,
      );
      expect(config1.effectivePitch!.adaptiveConfig!.initSizeDeg, 4.0);

      // With explicit pitch - should return pitch
      final config2 = DeadzoneConfig.explicit(
        roll: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        pitch: DeadzoneAxisConfig.adaptive(initSizeDeg: 3.0),
        shape: DeadzoneShape.ellipse,
      );
      expect(config2.effectivePitch!.adaptiveConfig!.initSizeDeg, 3.0);
    });

    test('should check if point is inside deadzone', () {
      final config = DeadzoneConfig.explicit(
        roll: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
        pitch: DeadzoneAxisConfig.adaptive(initSizeDeg: 3.0),
        shape: DeadzoneShape.ellipse,
      );

      // Inside
      expect(config.isInside(1.5, 2.0), true);

      // Outside on pitch
      expect(config.isInside(3.5, 2.0), false);

      // Outside on roll
      expect(config.isInside(1.5, 4.5), false);

      // Origin always inside
      expect(config.isInside(0.0, 0.0), true);
    });

    test('should round-trip JSON correctly with explicit axes', () {
      final original = DeadzoneConfig.explicit(
        roll: DeadzoneAxisConfig.adaptive(
          initSizeDeg: 4.0,
          sdFactorInit: 0.8,
          emaTcMsInit: 100,
          emaTcMsTarget: 2000,
          transitionMs: 2000,
        ),
        pitch: DeadzoneAxisConfig.static(initSizeDeg: 3.0, targetSizeDeg: 5.0),
        shape: DeadzoneShape.ellipse,
        varianceTracking: DeadzoneVarianceTracking.perMetronomePhase,
      );

      final json = original.toJson();
      final restored = DeadzoneConfig.fromJson(json);

      expect(restored.shape, original.shape);
      expect(restored.varianceTracking, original.varianceTracking);
      expect(
        restored.roll!.adaptiveConfig!.initSizeDeg,
        original.roll!.adaptiveConfig!.initSizeDeg,
      );
      expect(restored.roll!.transitionMs, original.roll!.transitionMs);
      expect(
        restored.pitch!.staticConfig!.sizeDeg.init,
        original.pitch!.staticConfig!.sizeDeg.init,
      );
    });
  });
}
