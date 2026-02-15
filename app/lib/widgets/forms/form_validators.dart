/// Reusable form validation utilities for consistent validation across programs
///
/// This library provides common validation functions that can be used
/// across different program setup forms to ensure consistent validation
/// behavior and error messages.
class FormValidators {
  
  /// Validates participant ID field
  /// 
  /// Requirements:
  /// - Non-empty after trimming whitespace
  /// - At least 1 character long
  /// 
  /// Returns null if valid, error message if invalid
  static String? participantId(String? value) {
    if (value == null || value.trim().isEmpty) {
      return 'Participant ID is required';
    }
    if (value.trim().isEmpty) {
      return 'Participant ID must be at least 1 character';
    }
    return null;
  }
  
  /// Validates required integer fields with optional range checking
  /// 
  /// Requirements:
  /// - Must be a valid integer
  /// - Must be within specified range (if provided)
  /// 
  /// Returns null if valid, error message if invalid
  static String? requiredInt(
    String? value, {
    int? min,
    int? max,
    String fieldName = 'Value',
  }) {
    if (value == null || value.trim().isEmpty) {
      return '$fieldName is required';
    }
    
    final parsed = int.tryParse(value.trim());
    if (parsed == null) {
      return '$fieldName must be a valid number';
    }
    
    if (min != null && parsed < min) {
      return '$fieldName must be at least $min';
    }
    
    if (max != null && parsed > max) {
      return '$fieldName must be at most $max';
    }
    
    return null;
  }
  
  /// Validates duration fields (seconds)
  /// 
  /// Requirements:
  /// - Must be a valid positive integer
  /// - Reasonable range for program durations (5-300 seconds)
  /// 
  /// Returns null if valid, error message if invalid
  static String? duration(String? value, {int? min, int? max}) {
    return requiredInt(
      value,
      min: min ?? 5,
      max: max ?? 300,
      fieldName: 'Duration',
    );
  }
  
  /// Validates balance test duration specifically
  /// 
  /// Requirements:
  /// - Between 5 and 60 seconds
  /// - Standard duration for balance tests
  /// 
  /// Returns null if valid, error message if invalid
  static String? balanceDuration(String? value) {
    return duration(value, min: 5, max: 60);
  }
  
  /// Validates exercise count fields
  /// 
  /// Requirements:
  /// - Must be a positive integer
  /// - Reasonable range for exercise repetitions (1-50)
  /// 
  /// Returns null if valid, error message if invalid
  static String? exerciseCount(String? value, {int? min, int? max}) {
    return requiredInt(
      value,
      min: min ?? 1,
      max: max ?? 50,
      fieldName: 'Exercise count',
    );
  }
  
  /// Validates that main exercise count is at least as many as pretest count
  /// 
  /// Requirements:
  /// - Main count should be >= pretest count for meaningful training
  /// 
  /// Returns null if valid, error message if invalid
  static String? validateExerciseCounts(String? pretestValue, String? mainValue) {
    final pretest = int.tryParse(pretestValue ?? '');
    final main = int.tryParse(mainValue ?? '');
    
    if (pretest == null || main == null) {
      return null; // Let individual field validators handle null/invalid values
    }
    
    if (main < pretest) {
      return 'Main exercise count should be at least equal to pretest count';
    }
    
    return null;
  }
  
  /// Validates threshold values (0.0 to 1.0 range)
  /// 
  /// Requirements:
  /// - Must be a valid decimal number
  /// - Must be between 0.0 and 1.0 inclusive
  /// 
  /// Returns null if valid, error message if invalid
  static String? threshold(String? value) {
    if (value == null || value.trim().isEmpty) {
      return 'Threshold value is required';
    }
    
    final parsed = double.tryParse(value.trim());
    if (parsed == null) {
      return 'Threshold must be a valid decimal number';
    }
    
    if (parsed < 0.0 || parsed > 1.0) {
      return 'Threshold must be between 0.0 and 1.0';
    }
    
    return null;
  }
  
  /// Validates factor values (positive multipliers)
  /// 
  /// Requirements:
  /// - Must be a valid positive decimal number
  /// - Reasonable range for multipliers (0.1 to 10.0)
  /// 
  /// Returns null if valid, error message if invalid
  static String? factor(String? value, {double? min, double? max}) {
    if (value == null || value.trim().isEmpty) {
      return 'Factor value is required';
    }
    
    final parsed = double.tryParse(value.trim());
    if (parsed == null) {
      return 'Factor must be a valid decimal number';
    }
    
    final minValue = min ?? 0.1;
    final maxValue = max ?? 10.0;
    
    if (parsed < minValue || parsed > maxValue) {
      return 'Factor must be between $minValue and $maxValue';
    }
    
    return null;
  }
  
  /// Validates percentage values (0 to 100)
  /// 
  /// Requirements:
  /// - Must be a valid number
  /// - Must be between 0 and 100 inclusive
  /// 
  /// Returns null if valid, error message if invalid
  static String? percentage(String? value) {
    if (value == null || value.trim().isEmpty) {
      return 'Percentage value is required';
    }
    
    final parsed = double.tryParse(value.trim());
    if (parsed == null) {
      return 'Percentage must be a valid number';
    }
    
    if (parsed < 0.0 || parsed > 100.0) {
      return 'Percentage must be between 0 and 100';
    }
    
    return null;
  }
  
  /// Validates that a dropdown selection has been made
  /// 
  /// Requirements:
  /// - Value must not be null
  /// 
  /// Returns null if valid, error message if invalid
  static String? requiredSelection<T>(T? value, String fieldName) {
    if (value == null) {
      return '$fieldName selection is required';
    }
    return null;
  }
  
  /// Validates email format (if needed for participant contact info)
  /// 
  /// Requirements:
  /// - Must match basic email pattern
  /// - Optional field (null/empty is allowed)
  /// 
  /// Returns null if valid, error message if invalid
  static String? optionalEmail(String? value) {
    if (value == null || value.trim().isEmpty) {
      return null; // Optional field
    }
    
    final emailRegex = RegExp(r'^[\w-\.]+@([\w-]+\.)+[\w-]{2,4}$');
    if (!emailRegex.hasMatch(value.trim())) {
      return 'Please enter a valid email address';
    }
    
    return null;
  }
  
  /// Validates slider/double values with range checking
  /// 
  /// Requirements:
  /// - Must be a valid double
  /// - Must be within specified range
  /// 
  /// Returns null if valid, error message if invalid
  static String? doubleRange(
    double? value, {
    required double min,
    required double max,
    String fieldName = 'Value',
  }) {
    if (value == null) {
      return '$fieldName is required';
    }
    
    if (value < min || value > max) {
      return '$fieldName must be between $min and $max';
    }
    
    return null;
  }
  
  /// Validates that at least one option is selected in a list
  /// 
  /// Requirements:
  /// - List must not be empty
  /// 
  /// Returns null if valid, error message if invalid
  static String? requireAtLeastOne<T>(List<T> values, String fieldName) {
    if (values.isEmpty) {
      return 'At least one $fieldName must be selected';
    }
    return null;
  }
  
  /// Validates that exactly one option is selected
  /// 
  /// Requirements:
  /// - Exactly one item in list
  /// 
  /// Returns null if valid, error message if invalid
  static String? requireExactlyOne<T>(List<T> values, String fieldName) {
    if (values.isEmpty) {
      return 'One $fieldName must be selected';
    }
    if (values.length > 1) {
      return 'Only one $fieldName can be selected';
    }
    return null;
  }
  
  /// Validates that integer is within a step interval
  /// 
  /// Requirements:
  /// - Value must be divisible by step (starting from min)
  /// 
  /// Returns null if valid, error message if invalid
  static String? stepInterval(int? value, int min, int step) {
    if (value == null) return null;
    
    if ((value - min) % step != 0) {
      return 'Value must be in steps of $step (starting from $min)';
    }
    
    return null;
  }

  /// Combines multiple validation functions for a single field
  /// 
  /// Runs all validators and returns the first error found,
  /// or null if all validators pass
  static String? combine(String? value, List<String? Function(String?)> validators) {
    for (final validator in validators) {
      final error = validator(value);
      if (error != null) {
        return error;
      }
    }
    return null;
  }
}