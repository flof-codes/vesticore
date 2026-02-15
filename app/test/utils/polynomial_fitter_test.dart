import 'package:flutter_test/flutter_test.dart';
import 'package:app/utils/polynomial_fitter.dart';

void main() {
  group('PolynomialFitter', () {
    group('fitPolynomial', () {
      test('should fit linear polynomial (order 1) to perfect line', () {
        // y = 2x + 1
        final xValues = [0.0, 1.0, 2.0, 3.0, 4.0];
        final yValues = [1.0, 3.0, 5.0, 7.0, 9.0];
        
        final result = PolynomialFitter.fitPolynomial(
          xValues: xValues,
          yValues: yValues,
          order: 1,
        );
        
        expect(result, isNotNull);
        expect(result!.coefficients.length, equals(2)); // a0, a1
        expect(result.coefficients[0], closeTo(1.0, 0.01)); // intercept
        expect(result.coefficients[1], closeTo(2.0, 0.01)); // slope
        expect(result.confidence, greaterThan(0.99)); // Should be perfect fit
      });

      test('should fit quadratic polynomial (order 2) to parabola', () {
        // y = x^2 - 2x + 1
        final xValues = [0.0, 1.0, 2.0, 3.0, 4.0, 5.0];
        final yValues = [1.0, 0.0, 1.0, 4.0, 9.0, 16.0];
        
        final result = PolynomialFitter.fitPolynomial(
          xValues: xValues,
          yValues: yValues,
          order: 2,
        );
        
        expect(result, isNotNull);
        expect(result!.coefficients.length, equals(3)); // a0, a1, a2
        expect(result.coefficients[0], closeTo(1.0, 0.01));
        expect(result.coefficients[1], closeTo(-2.0, 0.01));
        expect(result.coefficients[2], closeTo(1.0, 0.01));
      });

      test('should fit 5th order polynomial to complex data', () {
        // Generate some complex data
        final xValues = <double>[];
        final yValues = <double>[];
        
        for (double x = 0; x <= 5; x += 0.5) {
          xValues.add(x);
          // Complex function with noise
          final y = 2.0 + 3.0 * x - 0.5 * x * x + 0.1 * x * x * x;
          yValues.add(y);
        }
        
        final result = PolynomialFitter.fitPolynomial(
          xValues: xValues,
          yValues: yValues,
          order: 5,
        );
        
        expect(result, isNotNull);
        expect(result!.coefficients.length, equals(6)); // a0 through a5
        expect(result.confidence, greaterThan(0.0));
        
        // Test evaluation at a known point
        final evaluated = result.evaluate(2.0);
        final expected = 2.0 + 3.0 * 2.0 - 0.5 * 4.0 + 0.1 * 8.0;
        expect(evaluated, closeTo(expected, 1.0)); // Allow some error due to overfitting
      });

      test('should return null for insufficient data points', () {
        final xValues = [1.0, 2.0];
        final yValues = [2.0, 4.0];
        
        // Need at least 6 points for 5th order
        final result = PolynomialFitter.fitPolynomial(
          xValues: xValues,
          yValues: yValues,
          order: 5,
        );
        
        expect(result, isNull);
      });

      test('should return null for mismatched array lengths', () {
        final xValues = [1.0, 2.0, 3.0];
        final yValues = [2.0, 4.0]; // One less value
        
        final result = PolynomialFitter.fitPolynomial(
          xValues: xValues,
          yValues: yValues,
          order: 1,
        );
        
        expect(result, isNull);
      });

      test('should handle empty data', () {
        final xValues = <double>[];
        final yValues = <double>[];
        
        final result = PolynomialFitter.fitPolynomial(
          xValues: xValues,
          yValues: yValues,
          order: 1,
        );
        
        expect(result, isNull);
      });

      test('should handle single data point', () {
        final xValues = [1.0];
        final yValues = [2.0];
        
        // Cannot fit any polynomial with just one point
        final result = PolynomialFitter.fitPolynomial(
          xValues: xValues,
          yValues: yValues,
          order: 1,
        );
        
        expect(result, isNull);
      });

      test('should fit polynomials of various orders (1-10)', () {
        // Generate sufficient data points
        final xValues = List.generate(12, (i) => i.toDouble());
        final yValues = List.generate(12, (i) => (i * i + i + 1).toDouble());
        
        for (int order = 1; order <= 10; order++) {
          final result = PolynomialFitter.fitPolynomial(
            xValues: xValues,
            yValues: yValues,
            order: order,
          );
          
          expect(result, isNotNull, reason: 'Order $order should fit');
          expect(result!.coefficients.length, equals(order + 1));
        }
      });
    });

    group('PolynomialResult.evaluate', () {
      test('should evaluate polynomial correctly', () {
        // y = 2x^2 + 3x + 1
        final result = PolynomialResult(
          coefficients: [1.0, 3.0, 2.0], // a0, a1, a2
          confidence: 1.0,
        );
        
        expect(result.evaluate(0.0), equals(1.0));
        expect(result.evaluate(1.0), equals(6.0));
        expect(result.evaluate(2.0), equals(15.0));
        expect(result.evaluate(-1.0), equals(0.0)); // Will be clamped to 0
      });

      test('should clamp negative results to zero', () {
        // y = -x + 1
        final result = PolynomialResult(
          coefficients: [1.0, -1.0],
          confidence: 1.0,
        );
        
        expect(result.evaluate(0.0), equals(1.0));
        expect(result.evaluate(1.0), equals(0.0));
        expect(result.evaluate(2.0), equals(0.0)); // Clamped from -1
        expect(result.evaluate(5.0), equals(0.0)); // Clamped from -4
      });

      test('should handle empty coefficients', () {
        final result = PolynomialResult(
          coefficients: [],
          confidence: 0.0,
        );
        
        expect(result.evaluate(5.0), equals(0.0));
      });
    });

    group('generateCurvePoints', () {
      test('should generate smooth curve points', () {
        final polynomial = PolynomialResult(
          coefficients: [0.0, 1.0], // y = x
          confidence: 1.0,
        );
        
        final points = PolynomialFitter.generateCurvePoints(
          polynomial: polynomial,
          xMin: 0.0,
          xMax: 10.0,
          numPoints: 11,
        );
        
        expect(points.length, equals(11));
        expect(points.first.dx, equals(0.0));
        expect(points.first.dy, equals(0.0));
        expect(points.last.dx, equals(10.0));
        expect(points.last.dy, equals(10.0));
        
        // Check intermediate points
        expect(points[5].dx, equals(5.0));
        expect(points[5].dy, equals(5.0));
      });

      test('should handle minimum 2 points', () {
        final polynomial = PolynomialResult(
          coefficients: [1.0, 2.0],
          confidence: 1.0,
        );
        
        final points = PolynomialFitter.generateCurvePoints(
          polynomial: polynomial,
          xMin: 0.0,
          xMax: 5.0,
          numPoints: 1, // Should be corrected to 2
        );
        
        expect(points.length, equals(2));
        expect(points.first.dx, equals(0.0));
        expect(points.last.dx, equals(5.0));
      });

      test('should generate points for complex polynomial', () {
        final polynomial = PolynomialResult(
          coefficients: [1.0, 0.0, -0.5, 0.1], // y = 1 - 0.5x^2 + 0.1x^3
          confidence: 1.0,
        );
        
        final points = PolynomialFitter.generateCurvePoints(
          polynomial: polynomial,
          xMin: 0.0,
          xMax: 5.0,
          numPoints: 6,
        );
        
        expect(points.length, equals(6));
        
        // Check first point
        expect(points.first.dy, equals(1.0));
        
        // Check that points are evenly spaced in x
        for (int i = 0; i < points.length; i++) {
          expect(points[i].dx, closeTo(i.toDouble(), 0.01));
        }
      });
    });
  });
}