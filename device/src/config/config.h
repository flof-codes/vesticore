#ifndef CONFIG_H
#define CONFIG_H

// System-wide configuration constants

// IMU Hardware Configuration
// The actual hardware ODR when using LSM6DSV16X::OutputDataRate::ODR_3840HZ
#define SYSTEM_IMU_SAMPLE_RATE_HZ  3840

// Hardware Timer Configuration
// 10 MHz resolution for precise frequency control:
// At 1MHz:  1000000/3840 = 260.417 → 260 ticks = 3846.15 Hz (0.16% error)
// At 10MHz: 10000000/3840 = 2604.17 → 2604 ticks = 3840.25 Hz (0.006% error)
#define TIMER_RESOLUTION_HZ  10000000

// Data Tracking Configuration
// Rate at which data tracker processes samples (Hz)
// Note: Actual rate depends on configured output rate (default 100Hz)
#define SYSTEM_DATA_TRACKING_RATE_HZ  70

// Default calibration time
#define SYSTEM_CALIBRATION_TIME_MS  1000

// =============================================================================
// Orientation Filter Configuration
// =============================================================================

// Filter type selection (uncomment ONE):
#define ORIENTATION_FILTER_COMPLEMENTARY  0
#define ORIENTATION_FILTER_MAHONY         1
#define ORIENTATION_FILTER_MADGWICK       2

#define ORIENTATION_FILTER  ORIENTATION_FILTER_COMPLEMENTARY  // <<< CHANGE THIS

// Filter cutoff frequency (Hz) - used by all filter types
// Lower = slower correction = more gyro trust (better during motion)
// Higher = faster correction = more accel trust (better when stationary)
// Typical values: 0.5-2.0 Hz
#define FILTER_CUTOFF_HZ            2.0f

// Exercise Configuration
// Default countdown duration before exercises (in milliseconds)
#define SYSTEM_DEFAULT_COUNTDOWN_DURATION_MS 5000   // 5 seconds

// Performance Monitoring Configuration
// Set to 1 to enable TimingTracker, 0 to disable completely (zero overhead)
// Uses array-based O(1) lookups - safe for 4kHz hot paths
#define ENABLE_TIMING_TRACKER 1

// Selective slot enable bitmask (each bit = one slot, 1=enabled)
// Slot indices:
//   0: feedback_loop    4: serial_commands   8: audio_task      12: stream_orient
//   1: feedback_exec    5: command_update    9: orient_update   13: deadzone_apply
//   2: main_loop        6: imu_read         10: bias_filter     14: tactile
//   3: ble_update       7: audio_map        11: downsample      15: reserved
//
// Examples:
//   0xFFFF = all enabled (default)
//   0x0003 = only feedback_loop and feedback_exec (bits 0-1)
//   0x01C3 = feedback_loop, feedback_exec, audio_map, audio_task (bits 0,1,7,8)
//   0x0000 = all disabled (but counters still work)
#define TIMING_SLOTS_ENABLED 0x017F  // Core0: feedback_loop(0), feedback_exec(1), imu_read(6) | Core1: main_loop(2), ble_update(3), serial_commands(4), command_update(5), audio_task(8)

// Parallel SPI Configuration
// Set to 1 to enable parallel SPI reads for dual IMUs
// Set to 0 to use sequential reads
#define USE_PARALLEL_SPI_READ 0

// Streaming Configuration
// Maximum live update rate for home position and deadzone streams
#define SIMPLE_STREAMING_LIVE_RATE_HZ    10  // Max 10Hz for home/deadzone live updates

// Stream type identifiers (moved here from DataGateway.h for wider access)
#define STREAM_TYPE_ORIENTATION  1
#define STREAM_TYPE_HOME        2
#define STREAM_TYPE_DEADZONE    3

// Batch transfer marker
#define BATCH_MARKER 0x42415443  // "BATC" in hex

// Device Identification
#define DEVICE_ID 1  // Unique device identifier (change before flashing each device)

// Helper macros for stringification
#define STRINGIFY_HELPER(x) #x
#define STRINGIFY(x) STRINGIFY_HELPER(x)

// Auto-construct device name from ID: "VestiCore-1", "VestiCore-2", etc.
#define DEVICE_NAME "VestiCore-" STRINGIFY(DEVICE_ID)

#define FIRMWARE_VERSION "0.1.0"  // Current firmware version
#define HARDWARE_VERSION "0.1.1"  // Current hardware version

// Deadzone Configuration
#define DEADZONE_MAX_DEG           90.0f   // Maximum orientation range in degrees
#define DEADZONE_AUTO_MIN          0.1f    // Minimum adaptive deadzone size
#define DEADZONE_AUTO_MAX          25.0f   // Maximum adaptive deadzone size
#define DEADZONE_INITIAL           0.0f    // Default initial deadzone value
#define DEADZONE_MAX_PHASES        8       // Maximum metronome phases for RMS tracking

// Auto-sleep configuration
#define IDLE_TIMEOUT_MS (15UL * 60UL * 1000UL)  // 15 minutes in milliseconds

#endif // CONFIG_H