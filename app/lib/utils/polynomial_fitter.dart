import 'dart:math';
import 'package:flutter/gestures.dart';

/// Result of polynomial fitting  
class PolynomialResult {
  final List<double> coefficients;
  final double confidence;
  
  const PolynomialResult({
    required this.coefficients,
    required this.confidence,
  });
  
  /// Evaluate polynomial at given x value
  double evaluate(double x) {
    if (coefficients.isEmpty) return 0.0;
    
    double result = 0.0;
    for (int i = 0; i < coefficients.length; i++) {
      result += coefficients[i] * pow(x, i);
    }
    
    return result.clamp(0.0, double.infinity); // Ensure non-negative for thresholds
  }
}

/// Utility class for polynomial fitting using Flutter's built-in solver
class PolynomialFitter {
  /// Fit polynomial of specified order to data points
  static PolynomialResult? fitPolynomial({
    required List<double> xValues,
    required List<double> yValues,
    required int order,
  }) {
    if (xValues.length != yValues.length || xValues.length < order + 1) {
      return null; // Insufficient data
    }
    
    if (xValues.isEmpty || yValues.isEmpty) {
      return null;
    }
    
    try {
      // Prepare data for Flutter's LeastSquaresSolver
      final x = <double>[];
      final y = <double>[];
      final w = <double>[];
      
      for (int i = 0; i < xValues.length; i++) {
        x.add(xValues[i]);
        y.add(yValues[i]);
        w.add(1.0); // Equal weights for all points
      }
      
      // Use Flutter's LeastSquaresSolver
      final solver = LeastSquaresSolver(x, y, w);
      final solution = solver.solve(order);
      
      if (solution == null) return null;
      
      // Extract coefficients from solution
      final coefficients = solution.coefficients.toList();
      
      return PolynomialResult(
        coefficients: coefficients,
        confidence: solution.confidence,
      );
    } catch (e) {
      return null;
    }
  }
  
  /// Generate smooth curve points from polynomial
  static List<Offset> generateCurvePoints({
    required PolynomialResult polynomial,
    required double xMin,
    required double xMax,
    int numPoints = 100,
  }) {
    // Ensure at least 2 points
    if (numPoints < 2) numPoints = 2;
    
    final points = <Offset>[];
    final xStep = (xMax - xMin) / (numPoints - 1);
    
    for (int i = 0; i < numPoints; i++) {
      final x = xMin + i * xStep;
      final y = polynomial.evaluate(x);
      points.add(Offset(x, y));
    }
    
    return points;
  }
}