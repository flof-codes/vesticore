#ifndef VEC3_H
#define VEC3_H

#include "../compat/ArduinoCompat.h"
#include <cmath>
#include "../system/Logger.h"

/**
 * Simple 3D vector class for IMU calculations
 * Provides basic vector operations needed for calibration and orientation
 */
struct Vec3 {
    float x, y, z;

    // Constructors
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

    // Array access
    float& operator[](int i) {
        return (i == 0) ? x : (i == 1) ? y : z;
    }

    const float& operator[](int i) const {
        return (i == 0) ? x : (i == 1) ? y : z;
    }

    // Vector addition
    Vec3 operator+(const Vec3& v) const {
        return Vec3(x + v.x, y + v.y, z + v.z);
    }

    Vec3& operator+=(const Vec3& v) {
        x += v.x; y += v.y; z += v.z;
        return *this;
    }

    // Vector subtraction
    Vec3 operator-(const Vec3& v) const {
        return Vec3(x - v.x, y - v.y, z - v.z);
    }

    Vec3& operator-=(const Vec3& v) {
        x -= v.x; y -= v.y; z -= v.z;
        return *this;
    }

    // Scalar multiplication
    Vec3 operator*(float s) const {
        return Vec3(x * s, y * s, z * s);
    }

    Vec3& operator*=(float s) {
        x *= s; y *= s; z *= s;
        return *this;
    }

    // Scalar division
    Vec3 operator/(float s) const {
        return Vec3(x / s, y / s, z / s);
    }

    Vec3& operator/=(float s) {
        x /= s; y /= s; z /= s;
        return *this;
    }

    // Dot product
    float dot(const Vec3& v) const {
        return x * v.x + y * v.y + z * v.z;
    }

    // Cross product
    Vec3 cross(const Vec3& v) const {
        return Vec3(
            y * v.z - z * v.y,
            z * v.x - x * v.z,
            x * v.y - y * v.x
        );
    }

    // Magnitude squared (faster than magnitude)
    float magnitudeSquared() const {
        return x * x + y * y + z * z;
    }

    // Magnitude
    float magnitude() const {
        return sqrtf(magnitudeSquared());
    }

    // Normalize (returns normalized copy)
    Vec3 normalized() const {
        float mag = magnitude();
        if (mag < 1e-6f) return Vec3(0, 0, 0);  // Avoid division by zero
        return *this / mag;
    }

    // Normalize in place
    void normalize() {
        float mag = magnitude();
        if (mag >= 1e-6f) {
            *this /= mag;
        }
    }

    // Distance to another vector
    float distanceTo(const Vec3& v) const {
        return (*this - v).magnitude();
    }

    // Element-wise multiplication
    Vec3 elementwise(const Vec3& v) const {
        return Vec3(x * v.x, y * v.y, z * v.z);
    }

    // Set all components
    void set(float x_, float y_, float z_) {
        x = x_; y = y_; z = z_;
    }

    // Zero vector
    static Vec3 zero() { return Vec3(0, 0, 0); }

    // Unit vectors
    static Vec3 unitX() { return Vec3(1, 0, 0); }
    static Vec3 unitY() { return Vec3(0, 1, 0); }
    static Vec3 unitZ() { return Vec3(0, 0, 1); }

    // Print for debugging
    void print(const char* name = "Vec3") const {
        Logger::getInstance().printf("%s: [%.3f, %.3f, %.3f]\n", name, x, y, z);
    }
};

// Matrix-vector multiplication (3x3 matrix stored as float[3][3])
inline Vec3 matrixMultiply(const float matrix[3][3], const Vec3& v) {
    return Vec3(
        matrix[0][0] * v.x + matrix[0][1] * v.y + matrix[0][2] * v.z,
        matrix[1][0] * v.x + matrix[1][1] * v.y + matrix[1][2] * v.z,
        matrix[2][0] * v.x + matrix[2][1] * v.y + matrix[2][2] * v.z
    );
}

// Scalar * Vec3
inline Vec3 operator*(float s, const Vec3& v) {
    return v * s;
}

// Helper functions for common operations
namespace Vec3Utils {
    // Check if two vectors are approximately equal
    inline bool approxEqual(const Vec3& a, const Vec3& b, float epsilon = 1e-5f) {
        return fabsf(a.x - b.x) < epsilon &&
               fabsf(a.y - b.y) < epsilon &&
               fabsf(a.z - b.z) < epsilon;
    }

    // Linear interpolation
    inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
        return a * (1.0f - t) + b * t;
    }

    // Clamp vector components
    inline Vec3 clamp(const Vec3& v, float min, float max) {
        return Vec3(
            constrain(v.x, min, max),
            constrain(v.y, min, max),
            constrain(v.z, min, max)
        );
    }

    // Get maximum component
    inline float maxComponent(const Vec3& v) {
        return max(max(v.x, v.y), v.z);
    }

    // Get minimum component
    inline float minComponent(const Vec3& v) {
        return min(min(v.x, v.y), v.z);
    }

    // Get index of maximum component (0=X, 1=Y, 2=Z)
    inline int maxComponentIndex(const Vec3& v) {
        if (v.x >= v.y && v.x >= v.z) return 0;
        if (v.y >= v.z) return 1;
        return 2;
    }

    // Get index of minimum component
    inline int minComponentIndex(const Vec3& v) {
        if (v.x <= v.y && v.x <= v.z) return 0;
        if (v.y <= v.z) return 1;
        return 2;
    }
}

#endif // VEC3_H
