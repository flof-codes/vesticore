#ifndef ORIENTATION_TYPES_H
#define ORIENTATION_TYPES_H

#include <stdint.h>

/**
 * Basic pitch/roll/yaw data structure
 * Used for orientation tracking, home position offsets, deadzone thresholds, etc.
 */
struct PitchRollYaw {
    float pitch;  // Pitch value in degrees
    float roll;   // Roll value in degrees
    float yaw;    // Yaw value in degrees
};

// Alias for backward compatibility and semantic clarity in orientation contexts
using OrientationData = PitchRollYaw;

/**
 * Timestamped orientation sample
 * Used for data recording and analysis
 */
struct OrientationSample {
    uint32_t timestamp;  // milliseconds since tracking start
    float pitch;         // degrees, full precision
    float roll;          // degrees, full precision
    float yaw;           // degrees, full precision
};

/**
 * 3-axis acceleration data
 * Used for motion detection and analysis
 */
struct AccelerationData {
    float x;  // acceleration X axis (g)
    float y;  // acceleration Y axis (g)
    float z;  // acceleration Z axis (g)
};

/**
 * Combined downsampled data (orientation + acceleration)
 * Used for efficient data tracking at reduced sample rates
 */
struct DownsampledData {
    OrientationSample orientation;  // timestamp, pitch, roll, yaw
    float accelX;                   // acceleration X axis (g)
    float accelY;                   // acceleration Y axis (g)
    float accelZ;                   // acceleration Z axis (g)
};

#endif // ORIENTATION_TYPES_H