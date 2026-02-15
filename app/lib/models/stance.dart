import 'dart:convert';

enum BaseStanceType {
  twoFeet,
  narrow,
  tandem,
  singleLeg;

  String get displayName {
    switch (this) {
      case BaseStanceType.twoFeet:
        return 'Two-foot stance';
      case BaseStanceType.narrow:
        return 'Narrow stance';
      case BaseStanceType.tandem:
        return 'Tandem stance';
      case BaseStanceType.singleLeg:
        return 'Single-leg stance';
    }
  }

  int get baseDifficulty {
    switch (this) {
      case BaseStanceType.twoFeet:
        return 1;
      case BaseStanceType.narrow:
        return 2;
      case BaseStanceType.tandem:
        return 3;
      case BaseStanceType.singleLeg:
        return 4;
    }
  }
}

enum EyesCondition {
  open,
  closed;

  String get displayName {
    switch (this) {
      case EyesCondition.open:
        return 'Eyes Open';
      case EyesCondition.closed:
        return 'Eyes Closed';
    }
  }

  String get shortName {
    switch (this) {
      case EyesCondition.open:
        return 'EO';
      case EyesCondition.closed:
        return 'EC';
    }
  }
}

enum GroundCondition {
  hardGround,
  foam,
  tiltedForward,
  tiltedBackward,
  tiltedLeft,
  tiltedRight;

  String get displayName {
    switch (this) {
      case GroundCondition.hardGround:
        return 'Hard ground';
      case GroundCondition.foam:
        return 'Foam pad';
      case GroundCondition.tiltedForward:
        return 'Tilted forward';
      case GroundCondition.tiltedBackward:
        return 'Tilted backward';
      case GroundCondition.tiltedLeft:
        return 'Tilted left';
      case GroundCondition.tiltedRight:
        return 'Tilted right';
    }
  }

  String get shortName {
    switch (this) {
      case GroundCondition.hardGround:
        return 'flat';
      case GroundCondition.foam:
        return 'foam';
      case GroundCondition.tiltedForward:
        return 'tilt_fwd';
      case GroundCondition.tiltedBackward:
        return 'tilt_back';
      case GroundCondition.tiltedLeft:
        return 'tilt_left';
      case GroundCondition.tiltedRight:
        return 'tilt_right';
    }
  }

  double get difficultyMultiplier {
    switch (this) {
      case GroundCondition.hardGround:
        return 1.0;
      case GroundCondition.foam:
        return 1.5;
      case GroundCondition.tiltedForward:
        return 1.3;
      case GroundCondition.tiltedBackward:
        return 1.3;
      case GroundCondition.tiltedLeft:
        return 1.4;
      case GroundCondition.tiltedRight:
        return 1.4;
    }
  }

  /// Returns true if this is a tilted surface condition
  bool get isTilted {
    switch (this) {
      case GroundCondition.tiltedForward:
      case GroundCondition.tiltedBackward:
      case GroundCondition.tiltedLeft:
      case GroundCondition.tiltedRight:
        return true;
      case GroundCondition.hardGround:
      case GroundCondition.foam:
        return false;
    }
  }

  /// Get all tilted surface conditions for tilted program
  static List<GroundCondition> get tiltedProgramSurfaces => [
    GroundCondition.hardGround,
    GroundCondition.foam,
    GroundCondition.tiltedForward,
    GroundCondition.tiltedBackward,
    GroundCondition.tiltedLeft,
    GroundCondition.tiltedRight,
  ];
}

enum HandsCondition {
  free,
  crossed;

  String get displayName {
    switch (this) {
      case HandsCondition.free:
        return 'Hands free';
      case HandsCondition.crossed:
        return 'Hands crossed';
    }
  }

  String get shortName {
    switch (this) {
      case HandsCondition.free:
        return 'free';
      case HandsCondition.crossed:
        return 'crossed';
    }
  }

  double get difficultyMultiplier {
    switch (this) {
      case HandsCondition.free:
        return 1.0;
      case HandsCondition.crossed:
        return 1.2;
    }
  }
}

class Stance {
  final BaseStanceType baseStance;
  final GroundCondition ground;
  final HandsCondition hands;
  final EyesCondition eyes;

  const Stance({
    required this.baseStance,
    required this.ground,
    required this.hands,
    required this.eyes,
  });

  String get displayName {
    final parts = <String>[];

    // Base stance
    parts.add(baseStance.displayName);

    // Ground condition (add for all non-hard ground conditions)
    if (ground != GroundCondition.hardGround) {
      parts.add('on ${ground.displayName.toLowerCase()}');
    }

    // Hands condition
    parts.add('(${hands.displayName.toLowerCase()})');

    // Eyes condition
    parts.add('- ${eyes.displayName}');

    return parts.join(' ');
  }

  String get shortName {
    final parts = <String>[];

    // Base stance
    parts.add(baseStance.displayName.split(' ').first);

    // Ground condition
    if (ground.shortName.isNotEmpty) {
      parts.add(ground.shortName);
    }

    // Hands condition
    parts.add('(${hands.shortName})');

    // Eyes condition
    parts.add(eyes.shortName);

    return parts.join(' ');
  }

  double get difficultyScore {
    return baseStance.baseDifficulty *
        ground.difficultyMultiplier *
        hands.difficultyMultiplier *
        (eyes == EyesCondition.closed ? 1.3 : 1.0);
  }

  Map<String, dynamic> toJson() {
    return {
      'baseStance': baseStance.name,
      'ground': ground.name,
      'hands': hands.name,
      'eyes': eyes.name,
    };
  }

  factory Stance.fromJson(Map<String, dynamic> json) {
    return Stance(
      baseStance: BaseStanceType.values.byName(json['baseStance']),
      ground: GroundCondition.values.byName(json['ground']),
      hands: HandsCondition.values.byName(json['hands']),
      eyes: EyesCondition.values.byName(json['eyes']),
    );
  }

  /// Creates a Stance from a JSON string.
  /// The string should be a JSON object like: {"baseStance":"twoFeet",...}
  /// or a simple enum name like "twoFeet" (creates default stance with that base).
  factory Stance.fromJsonString(String jsonString) {
    // Try parsing as JSON object first
    try {
      final json = jsonDecode(jsonString) as Map<String, dynamic>;
      return Stance.fromJson(json);
    } catch (_) {
      // Try as simple base stance name
      try {
        final baseStance = BaseStanceType.values.byName(jsonString);
        return Stance(
          baseStance: baseStance,
          ground: GroundCondition.hardGround,
          hands: HandsCondition.free,
          eyes: EyesCondition.open,
        );
      } catch (_) {
        // Try legacy format
        return Stance.fromLegacyString(jsonString);
      }
    }
  }

  // For backward compatibility with old StanceType strings
  factory Stance.fromLegacyString(String legacyStance) {
    // Parse old format like "twoFootHandsFree", "narrowFoamHandsCrossed"
    final lower = legacyStance.toLowerCase();

    // Determine base stance
    BaseStanceType baseStance;
    if (lower.contains('twofoot')) {
      baseStance = BaseStanceType.twoFeet;
    } else if (lower.contains('narrow')) {
      baseStance = BaseStanceType.narrow;
    } else if (lower.contains('tandem')) {
      baseStance = BaseStanceType.tandem;
    } else if (lower.contains('singleleg')) {
      baseStance = BaseStanceType.singleLeg;
    } else {
      throw ArgumentError('Unknown legacy stance: $legacyStance');
    }

    // Determine ground condition
    final ground = lower.contains('foam')
        ? GroundCondition.foam
        : GroundCondition.hardGround;

    // Determine hands condition
    final hands = lower.contains('crossed')
        ? HandsCondition.crossed
        : HandsCondition.free;

    // Eyes condition not encoded in legacy format, default to open
    return Stance(
      baseStance: baseStance,
      ground: ground,
      hands: hands,
      eyes: EyesCondition.open,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is Stance &&
          baseStance == other.baseStance &&
          ground == other.ground &&
          hands == other.hands &&
          eyes == other.eyes;

  @override
  int get hashCode =>
      baseStance.hashCode ^ ground.hashCode ^ hands.hashCode ^ eyes.hashCode;
}

class StanceMatrix {
  static List<Stance> get allStances {
    final stances = <Stance>[];

    for (final baseStance in BaseStanceType.values) {
      for (final ground in GroundCondition.values) {
        for (final hands in HandsCondition.values) {
          for (final eyes in EyesCondition.values) {
            stances.add(
              Stance(
                baseStance: baseStance,
                ground: ground,
                hands: hands,
                eyes: eyes,
              ),
            );
          }
        }
      }
    }

    return stances;
  }

  static List<Stance> get allStancesSortedByDifficulty {
    return allStances
      ..sort((a, b) => a.difficultyScore.compareTo(b.difficultyScore));
  }

  static List<Stance> getStancesWithConditions({
    BaseStanceType? baseStance,
    GroundCondition? ground,
    HandsCondition? hands,
    EyesCondition? eyes,
  }) {
    return allStances.where((stance) {
      if (baseStance != null && stance.baseStance != baseStance) return false;
      if (ground != null && stance.ground != ground) return false;
      if (hands != null && stance.hands != hands) return false;
      if (eyes != null && stance.eyes != eyes) return false;
      return true;
    }).toList();
  }

  static Stance? getNextDifficulty(Stance current) {
    final sorted = allStancesSortedByDifficulty;
    final currentIndex = sorted.indexOf(current);
    if (currentIndex < sorted.length - 1) {
      return sorted[currentIndex + 1];
    }
    return null;
  }

  static Stance? getPreviousDifficulty(Stance current) {
    final sorted = allStancesSortedByDifficulty;
    final currentIndex = sorted.indexOf(current);
    if (currentIndex > 0) {
      return sorted[currentIndex - 1];
    }
    return null;
  }

  // Helper to get common stance configurations
  static Stance get basicTwoFeetEyesOpen => const Stance(
    baseStance: BaseStanceType.twoFeet,
    ground: GroundCondition.hardGround,
    hands: HandsCondition.free,
    eyes: EyesCondition.open,
  );

  static Stance get advancedSingleLegFoam => const Stance(
    baseStance: BaseStanceType.singleLeg,
    ground: GroundCondition.foam,
    hands: HandsCondition.crossed,
    eyes: EyesCondition.closed,
  );
}
