#ifndef STREAMING_PACKETS_HELPER_H
#define STREAMING_PACKETS_HELPER_H

#include "StreamingPackets.h"
#include "../types/OrientationTypes.h"

// ============================================================================
// LOW-LEVEL ENCODING/DECODING FUNCTIONS
// ============================================================================

// Pack 24-bit timestamp (little-endian)
inline void encodeTimestamp24(uint8_t* dest, uint32_t timestamp_ms) {
    dest[0] = timestamp_ms & 0xFF;
    dest[1] = (timestamp_ms >> 8) & 0xFF;
    dest[2] = (timestamp_ms >> 16) & 0xFF;
}

// Unpack 24-bit timestamp (little-endian)
inline uint32_t decodeTimestamp24(const uint8_t* src) {
    return src[0] | (src[1] << 8) | (src[2] << 16);
}

// Convert float degrees to int16_t centidegrees with rounding
inline int16_t encodeAngle(float angle_deg) {
    return (int16_t)(angle_deg * 100.0f + (angle_deg >= 0 ? 0.5f : -0.5f));
}

// Convert int16_t centidegrees to float degrees
inline float decodeAngle(int16_t angle_cdeg) {
    return angle_cdeg / 100.0f;
}

// ============================================================================
// HIGH-LEVEL CONVERSION FUNCTIONS
// ============================================================================

/**
 * Create OrientationPacket from timestamp and OrientationData
 */
inline OrientationPacket createOrientationPacket(
    uint32_t timestamp_ms,
    const OrientationData& data
) {
    OrientationPacket packet;
    encodeTimestamp24(packet.timestamp_ms, timestamp_ms);
    packet.pitch_cdeg = encodeAngle(data.pitch);
    packet.roll_cdeg = encodeAngle(data.roll);
    packet.yaw_cdeg = encodeAngle(data.yaw);
    return packet;
}

/**
 * Create OrientationPacket from OrientationSample
 */
inline OrientationPacket createOrientationPacket(
    const OrientationSample& sample
) {
    OrientationPacket packet;
    encodeTimestamp24(packet.timestamp_ms, sample.timestamp);
    packet.pitch_cdeg = encodeAngle(sample.pitch);
    packet.roll_cdeg = encodeAngle(sample.roll);
    packet.yaw_cdeg = encodeAngle(sample.yaw);
    return packet;
}

/**
 * Extract OrientationData from OrientationPacket
 * @param packet Source packet
 * @param timestamp_ms Output timestamp
 * @return OrientationData with decoded angles
 */
inline OrientationData extractOrientationData(
    const OrientationPacket& packet,
    uint32_t& timestamp_ms
) {
    timestamp_ms = decodeTimestamp24(packet.timestamp_ms);
    OrientationData data;
    data.pitch = decodeAngle(packet.pitch_cdeg);
    data.roll = decodeAngle(packet.roll_cdeg);
    data.yaw = decodeAngle(packet.yaw_cdeg);
    return data;
}

/**
 * Create HomePositionPacket from timestamp and angle offsets
 */
inline HomePositionPacket createHomePositionPacket(
    uint32_t timestamp_ms,
    float base_pitch, float base_roll, float base_yaw,
    float move_pitch, float move_roll, float move_yaw
) {
    HomePositionPacket packet;
    encodeTimestamp24(packet.timestamp_ms, timestamp_ms);
    packet.base_pitch_cdeg = encodeAngle(base_pitch);
    packet.base_roll_cdeg = encodeAngle(base_roll);
    packet.base_yaw_cdeg = encodeAngle(base_yaw);
    packet.move_pitch_cdeg = encodeAngle(move_pitch);
    packet.move_roll_cdeg = encodeAngle(move_roll);
    packet.move_yaw_cdeg = encodeAngle(move_yaw);
    return packet;
}

/**
 * Create HomePositionPacket with base offsets only (movement offsets = 0)
 */
inline HomePositionPacket createHomePositionPacket(
    uint32_t timestamp_ms,
    float base_pitch, float base_roll, float base_yaw
) {
    return createHomePositionPacket(
        timestamp_ms,
        base_pitch, base_roll, base_yaw,
        0.0f, 0.0f, 0.0f
    );
}

/**
 * Extract home position data from HomePositionPacket
 */
inline void extractHomePositionData(
    const HomePositionPacket& packet,
    uint32_t& timestamp_ms,
    float& base_pitch, float& base_roll, float& base_yaw,
    float& move_pitch, float& move_roll, float& move_yaw
) {
    timestamp_ms = decodeTimestamp24(packet.timestamp_ms);
    base_pitch = decodeAngle(packet.base_pitch_cdeg);
    base_roll = decodeAngle(packet.base_roll_cdeg);
    base_yaw = decodeAngle(packet.base_yaw_cdeg);
    move_pitch = decodeAngle(packet.move_pitch_cdeg);
    move_roll = decodeAngle(packet.move_roll_cdeg);
    move_yaw = decodeAngle(packet.move_yaw_cdeg);
}

/**
 * Create DeadZonePacket from timestamp and thresholds
 */
inline DeadZonePacket createDeadZonePacket(
    uint32_t timestamp_ms,
    float pitch_threshold,
    float roll_threshold,
    float yaw_threshold
) {
    DeadZonePacket packet;
    encodeTimestamp24(packet.timestamp_ms, timestamp_ms);
    packet.pitch_threshold_cdeg = encodeAngle(pitch_threshold);
    packet.roll_threshold_cdeg = encodeAngle(roll_threshold);
    packet.yaw_threshold_cdeg = encodeAngle(yaw_threshold);
    return packet;
}

/**
 * Create DeadZonePacket with pitch and roll only (yaw threshold = 0)
 */
inline DeadZonePacket createDeadZonePacket(
    uint32_t timestamp_ms,
    float pitch_threshold,
    float roll_threshold
) {
    return createDeadZonePacket(
        timestamp_ms,
        pitch_threshold, roll_threshold,
        0.0f
    );
}

/**
 * Extract deadzone thresholds from DeadZonePacket
 */
inline void extractDeadZoneData(
    const DeadZonePacket& packet,
    uint32_t& timestamp_ms,
    float& pitch_threshold,
    float& roll_threshold,
    float& yaw_threshold
) {
    timestamp_ms = decodeTimestamp24(packet.timestamp_ms);
    pitch_threshold = decodeAngle(packet.pitch_threshold_cdeg);
    roll_threshold = decodeAngle(packet.roll_threshold_cdeg);
    yaw_threshold = decodeAngle(packet.yaw_threshold_cdeg);
}

#endif // STREAMING_PACKETS_HELPER_H
