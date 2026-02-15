#ifndef STREAMING_PACKETS_H
#define STREAMING_PACKETS_H

#include <stdint.h>

// Stream type identifiers
#define STREAM_TYPE_ORIENTATION  1
#define STREAM_TYPE_HOME        2
#define STREAM_TYPE_DEADZONE    3

// Batch transfer marker
#define BATCH_MARKER 0x42415443  // "BATC"

// Binary packet formats for efficient BLE transmission
// All packets use 24-bit timestamps and int16_t centidegrees for compression

// 9 bytes - Orientation data
struct __attribute__((packed)) OrientationPacket {
    uint8_t timestamp_ms[3];  // 24-bit timestamp (max 16,777,215 ms = 4.66 hours)
    int16_t pitch_cdeg;       // Pitch in centidegrees (range: -18000 to +18000)
    int16_t roll_cdeg;        // Roll in centidegrees
    int16_t yaw_cdeg;         // Yaw in centidegrees
};

// 15 bytes - Home position offsets
struct __attribute__((packed)) HomePositionPacket {
    uint8_t timestamp_ms[3];     // 24-bit timestamp
    int16_t base_pitch_cdeg;     // Base pitch offset (centidegrees)
    int16_t base_roll_cdeg;      // Base roll offset (centidegrees)
    int16_t base_yaw_cdeg;       // Base yaw offset (centidegrees)
    int16_t move_pitch_cdeg;     // Movement pitch offset (centidegrees)
    int16_t move_roll_cdeg;      // Movement roll offset (centidegrees)
    int16_t move_yaw_cdeg;       // Movement yaw offset (centidegrees)
};

// 9 bytes - Deadzone thresholds (pitch, roll, yaw)
struct __attribute__((packed)) DeadZonePacket {
    uint8_t timestamp_ms[3];        // 24-bit timestamp
    int16_t pitch_threshold_cdeg;   // Pitch threshold (centidegrees)
    int16_t roll_threshold_cdeg;    // Roll threshold (centidegrees)
    int16_t yaw_threshold_cdeg;     // Yaw threshold (centidegrees)
};

// 13 bytes - Batch transfer header
struct __attribute__((packed)) BatchHeader {
    uint32_t marker;        // BATCH_MARKER (0x42415443 = "BATC")
    uint8_t stream_type;    // 1=orientation, 2=home, 3=deadzone
    uint32_t sample_count;
    uint32_t total_bytes;
};

#endif // STREAMING_PACKETS_H
