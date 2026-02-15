#ifndef ORIENTATION_ESTIMATOR_H
#define ORIENTATION_ESTIMATOR_H

#include "../compat/ArduinoCompat.h"
#include "../config/config.h"
#include "../types/OrientationTypes.h"
#include "../system/IRateConfigurable.h"
#include "../hardware/MultiIMU.h"
#include "../../include/common/Complementary.h"
#include "../../include/common/Mahony.h"
#include "../../include/common/Madgwick.h"
#include "../hardware/LSM6DSV16X_HybridBias.h"

// Select orientation filter based on config
#if ORIENTATION_FILTER == ORIENTATION_FILTER_COMPLEMENTARY
    using OrientationFilter = ComplementaryFilter;
    #define ORIENTATION_FILTER_NAME "Complementary"
#elif ORIENTATION_FILTER == ORIENTATION_FILTER_MAHONY
    using OrientationFilter = MahonyFilter;
    #define ORIENTATION_FILTER_NAME "Mahony"
#elif ORIENTATION_FILTER == ORIENTATION_FILTER_MADGWICK
    using OrientationFilter = MadgwickFilter;
    #define ORIENTATION_FILTER_NAME "Madgwick"
#else
    #error "Invalid ORIENTATION_FILTER value in config.h"
#endif

// Forward declarations
struct UserCalibrationData;

// Axis definitions
#define X_AXIS 0
#define Y_AXIS 1
#define Z_AXIS 2

// IMU axis mapping - DISABLED (calibration matrices handle this now)
// With motion-based calibration, axes are correctly transformed via rotation matrices
// Set to identity mapping (no swap): pitch→pitch, roll→roll, yaw→yaw
#define IMU_PITCH_AXIS Y_AXIS // Identity: pitch = pitch (was X_AXIS causing swap)
#define IMU_ROLL_AXIS X_AXIS  // Identity: roll = roll (was Y_AXIS causing swap)
#define IMU_YAW_AXIS Z_AXIS   // Yaw = yaw (unchanged)

// Inversion flags - set to -1 to invert, 1 for normal
#define IMU_INVERT_PITCH -1  // 1=normal, -1=inverted
#define IMU_INVERT_ROLL 1   // 1=normal, -1=inverted (calibration matrices handle orientation)
#define IMU_INVERT_YAW 1    // 1=normal, -1=inverted

class OrientationEstimator : public IRateConfigurable {
public:
    // Initialization states
    enum class InitState {
        NOT_INITIALIZED,
        HARDWARE_INIT,
        READY
    };

    /**
     * Constructor
     * @param targetFreqHz Target sampling frequency in Hz (default: 3840)
     */
    OrientationEstimator(
        uint32_t targetFreqHz = SYSTEM_IMU_SAMPLE_RATE_HZ
    );

    /**
     * Destructor
     */
    ~OrientationEstimator();

    /**
     * Initialize the orientation estimator hardware
     * @param enableSync Enable synchronization between IMUs (default: false)
     * @return true if hardware initialization successful
     */
    bool init(bool enableSync = false);

    /**
     * Get current initialization state
     * @return Current initialization state
     */
    InitState getInitState() const { return _initState; }

    /**
     * Check if system is ready for normal operation
     * @return true if system is initialized and ready
     */
    bool isReady() const { return _initState == InitState::READY; }

    /**
     * Check if new orientation data is available
     * @return true if new data is ready for processing
     */
    bool dataAvailable();
    
    /**
     * Optimized check and update that combines data availability check with processing.
     * Returns freshly computed orientation and acceleration directly via output params.
     * @param orientationOut Optional pointer to receive orientation (raw, no home offset)
     * @param accelOut Optional pointer to receive averaged acceleration
     * @return true if data was available and processed successfully
     */
    bool checkAndUpdate(OrientationData* orientationOut = nullptr,
                        AccelerationData* accelOut = nullptr);

    /**
     * Process new IMU data 
     * During calibration: accumulates calibration samples
     * During normal operation: updates orientation estimate
     * @return true if data was processed successfully
     */
    bool update();

    /**
     * Get current raw orientation data
     *
     * Returns raw sensor fusion output without home position offset.
     * Home position offsets should be applied by HomePositionManager elsewhere.
     *
     * NOTE: For hot path usage, prefer checkAndUpdate() which returns values
     * directly via output parameters to avoid extra function call overhead.
     *
     * @return OrientationData struct with pitch/roll/yaw values
     */
    OrientationData getOrientationData() const;

    /**
     * Get all orientation angles at once (thread-safe)
     * @param pitch Reference to store pitch angle in degrees
     * @param roll Reference to store roll angle in degrees
     * @param yaw Reference to store yaw angle in degrees
     */
    void getOrientation(float &pitch, float &roll, float &yaw) const {
        OrientationData data = getOrientationData();
        pitch = data.pitch;
        roll = data.roll;
        yaw = data.yaw;
    }


    /**
     * Get the counter of the last orientation update
     * @return Update counter value
     */
    uint32_t getLastUpdateCounter() const { return _totalSamples; }


    /**
     * Reset all filters and bias estimators
     */
    void reset();

    /**
     * Load user-specific calibration data from motion-based calibration
     * @param calibData Pointer to UserCalibrationData structure
     */
    void loadCalibration(const UserCalibrationData* calibData);

    /**
     * Check if calibration is loaded
     * @return true if motion-based calibration is active
     */
    bool isCalibrationLoaded() const { return _calibrationLoaded; }

    /**
     * Check if bias estimation is valid for both IMUs
     * @return true if both IMUs have valid bias estimates
     */
    bool isBiasValid() const;

    /**
     * Get bias values for both IMUs
     * @param accelBiasLeft Array to store left IMU accelerometer bias [3]
     * @param gyroBiasLeft Array to store left IMU gyroscope bias [3]
     * @param accelBiasRight Array to store right IMU accelerometer bias [3]
     * @param gyroBiasRight Array to store right IMU gyroscope bias [3]
     */
    void getBiasValues(float accelBias1[3], float gyroBias1[3], 
                       float accelBias2[3], float gyroBias2[3]);

    /**
     * Get current temperature readings
     * @param tempLeft Reference to store left IMU temperature
     * @param tempRight Reference to store right IMU temperature
     */
    void getTemperatures(float &temp1, float &temp2) const;

    /**
     * Get current raw IMU data (after bias correction)
     * @param data Reference to store the corrected IMU data
     */
    void getBiasAndRotationCorrectedData(MultiIMU::DualImuData &data) const;

    /**
     * Get individual filter outputs (before averaging)
     * @param pitchLeft Reference to store filter 1 pitch
     * @param rollLeft Reference to store filter 1 roll
     * @param yawLeft Reference to store filter 1 yaw
     * @param pitchRight Reference to store filter 2 pitch
     * @param rollRight Reference to store filter 2 roll
     * @param yawRight Reference to store filter 2 yaw
     */
    void getDualFilterOrientations(float &pitch1, float &roll1, float &yaw1,
                                   float &pitch2, float &roll2, float &yaw2) const;

    /**
     * Get actual sampling frequency
     * @return Actual frequency in Hz
     */
    uint32_t getActualFrequency() const;

    /**
     * Get performance statistics
     * @param totalSamples Reference to store total samples processed
     * @param validSamples Reference to store valid samples processed
     */
    void getSamplingStatistics(unsigned long &totalSamples, unsigned long &validSamples) const;

    /**
     * Get averaged acceleration from both IMUs (bias and rotation corrected)
     * Automatically handles single IMU fallback if one IMU is unavailable
     * @return AccelerationData struct with averaged x/y/z values
     */
    AccelerationData getAccelerationData() const;

    /**
     * Get access to the MultiIMU instance for diagnostics
     * @return Pointer to MultiIMU instance
     */
    MultiIMU* getMultiIMU() const { return _multiImu; }

    /**
     * Reconfigure the sampling rate at runtime (IRateConfigurable interface)
     * Updates MultiIMU ODR, orientation filters, and bias update skip factor
     * Should be called before exercise start to match device configuration
     *
     * @param imuRateHz New IMU sampling frequency in Hz
     * @param outputRateHz Downsampled output frequency (unused by OrientationEstimator)
     */
    void reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) override;

private:
    // Core components
    MultiIMU* _multiImu;
    OrientationFilter* _filter1;
    OrientationFilter* _filter2;
    LSM6DSV16X_HybridBias* _biasEstimator1;
    LSM6DSV16X_HybridBias* _biasEstimator2;

    // Configuration
    uint32_t _targetFreqHz;

    // Initialization state
    InitState _initState;

    // Motion-based calibration data
    bool _calibrationLoaded;
    float _calibration_left_to_head[3][3];
    float _calibration_right_to_head[3][3];

    // State
    bool _hardwareInitialized;
    
    // Working variables for calculations (still needed for internal processing)
    float _pitch;
    float _roll;
    float _yaw;
    float _leftImuTemperature;
    float _rightImuTemperature;


    // Current data
    MultiIMU::DualImuData _rawImuData;
    MultiIMU::DualImuData _biasAndRotationCorrectedData;
    
    // Averaged acceleration data (updated in updateOrientation())
    LSM6DSV16X::AccelData _averagedAcceleration;

    // Performance tracking
    unsigned long _totalSamples;
    unsigned long _validSamples;

    // Optimization: Reduce update frequencies using sample counters
    uint8_t _biasUpdateCounter;
    uint8_t _biasUpdateSkipFactor;  // Calculated from sample rate to maintain ~960 Hz bias updates
    uint16_t _temperatureUpdateCounter;
    uint16_t _temperatureUpdateSkipFactor;  // Calculated from sample rate to maintain ~1 Hz temperature updates

    // Constants
    static constexpr uint32_t TEMPERATURE_UPDATE_HZ = 1; // Temperature update frequency (Hz)
    static constexpr uint32_t BIAS_UPDATE_TARGET_HZ = 960; // Target bias update frequency (Hz)

    // Private methods
    void updateTemperatures();
    bool updateOrientation();
    bool updateOrientationInternal();
    void applyCalibrationMatrix(float& ax, float& ay, float& az,
                               float& gx, float& gy, float& gz,
                               const float matrix[3][3]);
    void normalizeVector(float v[3]);
    void crossProduct(const float a[3], const float b[3], float result[3]);
    float dotProduct(const float a[3], const float b[3]);
    float normalizeAngle(float angle);
    void applyAxisMapping(float &pitch, float &roll, float &yaw);
};

#endif // ORIENTATION_ESTIMATOR_H
