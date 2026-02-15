#include "OrientationEstimator.h"
#include "../system/Logger.h"
#include "../system/TimingTracker.h"
#include "../commands/CMD/CalibrationTypes.h"
#include "../config/config.h"

OrientationEstimator::OrientationEstimator(
    uint32_t targetFreqHz
) : _targetFreqHz(targetFreqHz),
    _initState(InitState::NOT_INITIALIZED),
    _calibrationLoaded(false),
    _hardwareInitialized(false),
    _pitch(0.0f),
    _roll(0.0f),
    _yaw(0.0f),
    _leftImuTemperature(25.0f),
    _rightImuTemperature(25.0f),
    _averagedAcceleration{0.0f, 0.0f, 0.0f},  // Declared at line 282, before _totalSamples
    _totalSamples(0),
    _validSamples(0),
    _biasUpdateCounter(0),
    _biasUpdateSkipFactor(std::max(1UL, (unsigned long)(_targetFreqHz / BIAS_UPDATE_TARGET_HZ))),
    _temperatureUpdateCounter(0),
    _temperatureUpdateSkipFactor(std::max(1UL, (unsigned long)(_targetFreqHz / TEMPERATURE_UPDATE_HZ)))
{
    _multiImu = new MultiIMU(_targetFreqHz, true);

    // Create filter instances (will be properly initialized after MultiIMU init)
    _filter1 = nullptr;
    _filter2 = nullptr;

    // Create hybrid bias estimator instances (optimized for high-speed operation)
    _biasEstimator1 = new LSM6DSV16X_HybridBias(_targetFreqHz);
    _biasEstimator2 = new LSM6DSV16X_HybridBias(_targetFreqHz);

}

OrientationEstimator::~OrientationEstimator() {
    if (_multiImu) {
        delete _multiImu;
        _multiImu = nullptr;
    }
    
    if (_filter1) {
        delete _filter1;
        _filter1 = nullptr;
    }
    
    if (_filter2) {
        delete _filter2;
        _filter2 = nullptr;
    }
    
    if (_biasEstimator1) {
        delete _biasEstimator1;
        _biasEstimator1 = nullptr;
    }
    
    if (_biasEstimator2) {
        delete _biasEstimator2;
        _biasEstimator2 = nullptr;
    }
}

bool OrientationEstimator::init(bool enableSync) {
    if (_hardwareInitialized) {
        return true;
    }
    
    LOG_INFO("Initializing Orientation Estimator Hardware...");
    _initState = InitState::HARDWARE_INIT;
    
    // Initialize MultiIMU (enableSync already passed in constructor)
    if (!_multiImu || !_multiImu->init()) {
        LOG_ERROR("Failed to initialize MultiIMU");
        _initState = InitState::NOT_INITIALIZED;
        return false;
    }
    
    // Get actual frequency and create filters
    uint32_t actualFreq = _multiImu->getActualFrequency();
    _filter1 = new OrientationFilter(FILTER_CUTOFF_HZ, actualFreq);
    _filter2 = new OrientationFilter(FILTER_CUTOFF_HZ, actualFreq);

    if (!_filter1 || !_filter2) {
        LOG_ERROR("Failed to create orientation filters");
        _initState = InitState::NOT_INITIALIZED;
        return false;
    }

    // EMA functionality moved to HomePositionManager and DataTracker

    // Initialize temperatures
    updateTemperatures();
    
    _hardwareInitialized = true;
    _initState = InitState::READY;

    LOG_INFO("Hardware initialized successfully!");
    Logger::getInstance().printf("Target frequency: %d Hz, Actual frequency: %d Hz\n", _targetFreqHz, actualFreq);
    Logger::getInstance().printf("%s filter: cutoff=%.1f Hz\n", ORIENTATION_FILTER_NAME, FILTER_CUTOFF_HZ);
    LOG_INFO("Using LSM6DSV16X_HybridBias for advanced bias estimation");
    LOG_INFO("System ready for operation. Load motion-based calibration from storage before exercises.");

    return true;
}

bool OrientationEstimator::dataAvailable() {
    if (!_hardwareInitialized || !_multiImu) {
        return false;
    }
    
    return _multiImu->dataReady();
}

bool OrientationEstimator::checkAndUpdate(OrientationData* orientationOut,
                                         AccelerationData* accelOut) {
    // During normal operation, use optimized method
    if (_initState == InitState::READY) {
        _totalSamples++;

        // Use parallel SPI reads for ~40µs savings when enabled
        TIMING_START_IDX(TIMING_IDX_IMU_READ);
#if USE_PARALLEL_SPI_READ
        bool imuReady = _multiImu->checkAndReadParallel(_rawImuData);
#else
        bool imuReady = _multiImu->checkAndRead(_rawImuData);
#endif
        TIMING_END_IDX(TIMING_IDX_IMU_READ);

        if (!imuReady) {
            return false;
        }

        _validSamples++;

        // Continue with the rest of updateOrientation logic
        TIMING_START_IDX(TIMING_IDX_BIAS_FILTER);
        bool updated = updateOrientationInternal();
        TIMING_END_IDX(TIMING_IDX_BIAS_FILTER);

        // Return freshly computed values to caller to avoid extra atomic loads in hot paths
        if (updated) {
            if (orientationOut) {
                orientationOut->pitch = _pitch;
                orientationOut->roll = _roll;
                orientationOut->yaw = _yaw;
            }
            if (accelOut) {
                accelOut->x = _averagedAcceleration.x;
                accelOut->y = _averagedAcceleration.y;
                accelOut->z = _averagedAcceleration.z;
            }
        }

        return updated;
    }
    
    return false;
}

bool OrientationEstimator::updateOrientation() {
    _totalSamples++;
    
    // Read data from both IMUs
    if (!_multiImu->read(_rawImuData)) {
        return false;
    }
    
    _validSamples++;
    
    return updateOrientationInternal();
}

bool OrientationEstimator::updateOrientationInternal() {

    // Check which IMUs are available for fault tolerance
    bool leftImuAvailable = _multiImu->isLeftImuAvailable();
    bool rightImuAvailable = _multiImu->isRightImuAvailable();

    // Optimize: Extract data directly from _rawImuData to local variables (compiler keeps in registers)
    // No struct copy needed - we work with local variables and only store corrected values at the end
    float leftImu_accelX = _rawImuData.left.accel.x;
    float leftImu_accelY = _rawImuData.left.accel.y;
    float leftImu_accelZ = _rawImuData.left.accel.z;
    float leftImu_gyroX = _rawImuData.left.gyro.x;
    float leftImu_gyroY = _rawImuData.left.gyro.y;
    float leftImu_gyroZ = _rawImuData.left.gyro.z;

    float rightImu_accelX = _rawImuData.right.accel.x;
    float rightImu_accelY = _rawImuData.right.accel.y;
    float rightImu_accelZ = _rawImuData.right.accel.z;
    float rightImu_gyroX = _rawImuData.right.gyro.x;
    float rightImu_gyroY = _rawImuData.right.gyro.y;
    float rightImu_gyroZ = _rawImuData.right.gyro.z;

    // Optimize: Update bias estimation at ~960 Hz (skip factor scales with sample rate)
    _biasUpdateCounter++;
    bool updateBias = (_biasUpdateCounter % _biasUpdateSkipFactor == 0);

    // Add samples to bias estimators only for available IMUs
    if (leftImuAvailable) {
        if (updateBias) {
            _biasEstimator1->addSample(leftImu_accelX, leftImu_accelY, leftImu_accelZ, leftImu_gyroX, leftImu_gyroY, leftImu_gyroZ, _leftImuTemperature);
        }
        _biasEstimator1->correctReading(leftImu_accelX, leftImu_accelY, leftImu_accelZ, leftImu_gyroX, leftImu_gyroY, leftImu_gyroZ, _leftImuTemperature);
    }

    if (rightImuAvailable) {
        if (updateBias) {
            _biasEstimator2->addSample(rightImu_accelX, rightImu_accelY, rightImu_accelZ, rightImu_gyroX, rightImu_gyroY, rightImu_gyroZ, _rightImuTemperature);
        }
        _biasEstimator2->correctReading(rightImu_accelX, rightImu_accelY, rightImu_accelZ, rightImu_gyroX, rightImu_gyroY, rightImu_gyroZ, _rightImuTemperature);
    }

    // Apply motion-based calibration matrices (IMU frame → head frame)
    // This transforms both IMUs into the head-centered coordinate system
    if (_calibrationLoaded) {
        if (leftImuAvailable) {
            applyCalibrationMatrix(leftImu_accelX, leftImu_accelY, leftImu_accelZ,
                                  leftImu_gyroX, leftImu_gyroY, leftImu_gyroZ,
                                  _calibration_left_to_head);

            _biasAndRotationCorrectedData.left.accel.x = leftImu_accelX;
            _biasAndRotationCorrectedData.left.accel.y = leftImu_accelY;
            _biasAndRotationCorrectedData.left.accel.z = leftImu_accelZ;
            _biasAndRotationCorrectedData.left.gyro.x = leftImu_gyroX;
            _biasAndRotationCorrectedData.left.gyro.y = leftImu_gyroY;
            _biasAndRotationCorrectedData.left.gyro.z = leftImu_gyroZ;
        }

        if (rightImuAvailable) {
            applyCalibrationMatrix(rightImu_accelX, rightImu_accelY, rightImu_accelZ,
                                  rightImu_gyroX, rightImu_gyroY, rightImu_gyroZ,
                                  _calibration_right_to_head);

            _biasAndRotationCorrectedData.right.accel.x = rightImu_accelX;
            _biasAndRotationCorrectedData.right.accel.y = rightImu_accelY;
            _biasAndRotationCorrectedData.right.accel.z = rightImu_accelZ;
            _biasAndRotationCorrectedData.right.gyro.x = rightImu_gyroX;
            _biasAndRotationCorrectedData.right.gyro.y = rightImu_gyroY;
            _biasAndRotationCorrectedData.right.gyro.z = rightImu_gyroZ;
        }
    }

    // Update filters only for available IMUs and compute orientation
    // Note: Gyro values are already in rad/s from LSM6DSV16X driver
    if (leftImuAvailable && rightImuAvailable) {
        // Dual IMU mode - use both filters and average
        _filter1->update(
            leftImu_accelX, leftImu_accelY, leftImu_accelZ,
            leftImu_gyroX, leftImu_gyroY, leftImu_gyroZ
        );

        _filter2->update(
            rightImu_accelX, rightImu_accelY, rightImu_accelZ,
            rightImu_gyroX, rightImu_gyroY, rightImu_gyroZ
        );
        
        // Optimize: Average the outputs from both filters (multiply by 0.5 is faster than divide by 2)
        _pitch = (_filter1->getPitch() + _filter2->getPitch()) * 0.5f;
        _roll = (_filter1->getRoll() + _filter2->getRoll()) * 0.5f;
        _yaw = (_filter1->getYaw() + _filter2->getYaw()) * 0.5f;

        // Optimize: Average the accelerations from both IMUs
        _averagedAcceleration.x = (leftImu_accelX + rightImu_accelX) * 0.5f;
        _averagedAcceleration.y = (leftImu_accelY + rightImu_accelY) * 0.5f;
        _averagedAcceleration.z = (leftImu_accelZ + rightImu_accelZ) * 0.5f;
    } else if (leftImuAvailable) {
        // Single IMU mode - use only filter 1
        _filter1->update(
            leftImu_accelX, leftImu_accelY, leftImu_accelZ,
            leftImu_gyroX, leftImu_gyroY, leftImu_gyroZ
        );
        
        _pitch = _filter1->getPitch();
        _roll = _filter1->getRoll();
        _yaw = _filter1->getYaw();
        
        // Use left IMU acceleration only
        _averagedAcceleration.x = leftImu_accelX;
        _averagedAcceleration.y = leftImu_accelY;
        _averagedAcceleration.z = leftImu_accelZ;
    } else if (rightImuAvailable) {
        // Single IMU mode - use only filter 2
        _filter2->update(
            rightImu_accelX, rightImu_accelY, rightImu_accelZ,
            rightImu_gyroX, rightImu_gyroY, rightImu_gyroZ
        );
        
        _pitch = _filter2->getPitch();
        _roll = _filter2->getRoll();
        _yaw = _filter2->getYaw();
        
        // Use right IMU acceleration only
        _averagedAcceleration.x = rightImu_accelX;
        _averagedAcceleration.y = rightImu_accelY;
        _averagedAcceleration.z = rightImu_accelZ;
    } else {
        // No IMUs available - this shouldn't happen if MultiIMU is working correctly
        return false;
    }

    // Apply axis mapping and inversion
    applyAxisMapping(_pitch, _roll, _yaw);

    // Update temperatures periodically (sample-based, similar to bias updates)
    _temperatureUpdateCounter++;
    if (_temperatureUpdateCounter % _temperatureUpdateSkipFactor == 0) {
        updateTemperatures();
    }

    return true;
}


bool OrientationEstimator::update() {
    if (!_hardwareInitialized || !_multiImu) {
        return false;
    }
    
    // Handle different states
    switch (_initState) {
        case InitState::READY:
            return updateOrientation();

        default:
            return false; // Not ready for data processing
    }
}

void OrientationEstimator::reset() {
    if (!_hardwareInitialized) {
        return;
    }
    
    // Reset filters
    if (_filter1 && _filter2) {
        _filter1->reset();
        _filter2->reset();
    }
    
    // Reset bias estimators
    if (_biasEstimator1 && _biasEstimator2) {
        delete _biasEstimator1;
        delete _biasEstimator2;
        _biasEstimator1 = new LSM6DSV16X_HybridBias(_targetFreqHz);
        _biasEstimator2 = new LSM6DSV16X_HybridBias(_targetFreqHz);
    }
    
    // Reset orientation variables
    _pitch = _roll = _yaw = 0.0f;
    // EMA variables moved to HomePositionManager and DataTracker

    // Reset performance counters
    _totalSamples = 0;
    _validSamples = 0;
    _biasUpdateCounter = 0;
    _temperatureUpdateCounter = 0;

    // Reset init state to HARDWARE_INIT
    _initState = InitState::HARDWARE_INIT;

    // Home position is now managed externally by HomePositionManager

    LOG_INFO("Orientation Estimator reset completed.");
}

bool OrientationEstimator::isBiasValid() const {
    if (_biasEstimator1 && _biasEstimator2) {
        return _biasEstimator1->isBiasValid() && _biasEstimator2->isBiasValid();
    }
    return false;
}

void OrientationEstimator::getBiasValues(float accelBiasLeft[3], float gyroBiasLeft[3], 
                                        float accelBiasRight[3], float gyroBiasRight[3]) {
    if (_biasEstimator1 && _biasEstimator2) {
        _biasEstimator1->getBias(accelBiasLeft, gyroBiasLeft);
        _biasEstimator2->getBias(accelBiasRight, gyroBiasRight);
    } else {
        // Initialize to zero if estimators don't exist
        for (int i = 0; i < 3; i++) {
            accelBiasLeft[i] = gyroBiasLeft[i] = 0.0f;
            accelBiasRight[i] = gyroBiasRight[i] = 0.0f;
        }
    }
}

void OrientationEstimator::getTemperatures(float &tempLeft, float &tempRight) const {
    tempLeft = _leftImuTemperature;
    tempRight = _rightImuTemperature;
}

void OrientationEstimator::getBiasAndRotationCorrectedData(MultiIMU::DualImuData &data) const {
    data = _biasAndRotationCorrectedData;
}

void OrientationEstimator::getDualFilterOrientations(float &pitchLeft, float &rollLeft, float &yawLeft,
                                                     float &pitchRight, float &rollRight, float &yawRight) const {
    if (_filter1 && _filter2) {
        pitchLeft = _filter1->getPitch();
        rollLeft = _filter1->getRoll();
        yawLeft = _filter1->getYaw();
        
        pitchRight = _filter2->getPitch();
        rollRight = _filter2->getRoll();
        yawRight = _filter2->getYaw();
    } else {
        pitchLeft = rollLeft = yawLeft = 0.0f;
        pitchRight = rollRight = yawRight = 0.0f;
    }
}

uint32_t OrientationEstimator::getActualFrequency() const {
    if (_multiImu) {
        return _multiImu->getActualFrequency();
    }
    return 0;
}

void OrientationEstimator::getSamplingStatistics(unsigned long &totalSamples, unsigned long &validSamples) const {
    totalSamples = _totalSamples;
    validSamples = _validSamples;
}

AccelerationData OrientationEstimator::getAccelerationData() const {
    AccelerationData data;
    data.x = _averagedAcceleration.x;
    data.y = _averagedAcceleration.y;
    data.z = _averagedAcceleration.z;
    return data;
}

void OrientationEstimator::reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) {
    // outputRateHz is unused - OrientationEstimator only cares about IMU rate
    (void)outputRateHz;

    if (!_hardwareInitialized || !_multiImu) {
        LOG_ERROR_SENSOR("Cannot reconfigure rate - not initialized");
        return;
    }

    // Change IMU ODR via MultiIMU
    uint32_t actualFreq = _multiImu->setOutputDataRate(imuRateHz);

    if (actualFreq == 0) {
        LOG_ERROR_SENSOR("Failed to set IMU frequency");
        return;
    }

    // Update target frequency
    _targetFreqHz = actualFreq;

    // Recalculate skip factors for new rate
    // Maintains ~960 Hz bias updates regardless of input rate
    _biasUpdateSkipFactor = std::max(1UL, (unsigned long)(actualFreq / BIAS_UPDATE_TARGET_HZ));
    // Maintains ~1 Hz temperature updates regardless of input rate
    _temperatureUpdateSkipFactor = std::max(1UL, (unsigned long)(actualFreq / TEMPERATURE_UPDATE_HZ));

    // Reconfigure orientation filters without losing state
    if (_filter1 && _filter2) {
        _filter1->reconfigureRate(actualFreq);
        _filter2->reconfigureRate(actualFreq);
    }

    // Reconfigure bias estimators without losing learned bias
    if (_biasEstimator1 && _biasEstimator2) {
        _biasEstimator1->reconfigureRate(actualFreq);
        _biasEstimator2->reconfigureRate(actualFreq);
    }

    // Reset bias update counter
    _biasUpdateCounter = 0;

    LOGF_INFO_SENSOR("Rate reconfigured: %u Hz, bias skip factor: %u", actualFreq, _biasUpdateSkipFactor);
}

void OrientationEstimator::updateTemperatures() {
    if (_multiImu && _multiImu->getLeftImu() && _multiImu->getRightImu()) {
        _multiImu->getLeftImu()->readTemperature(_leftImuTemperature);
        _multiImu->getRightImu()->readTemperature(_rightImuTemperature);
    }
}

void OrientationEstimator::normalizeVector(float v[3]) {
    float magnitude = sqrtf(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
    if (magnitude > 0.0f) {
        v[0] /= magnitude;
        v[1] /= magnitude;
        v[2] /= magnitude;
    }
}

void OrientationEstimator::crossProduct(const float a[3], const float b[3], float result[3]) {
    result[0] = a[1] * b[2] - a[2] * b[1];
    result[1] = a[2] * b[0] - a[0] * b[2];
    result[2] = a[0] * b[1] - a[1] * b[0];
}

float OrientationEstimator::dotProduct(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

// Home position methods removed - now handled by HomePositionManager

float OrientationEstimator::normalizeAngle(float angle) {
    // Normalize angle to [-180, 180] range
    while (angle > 180.0f) angle -= 360.0f;
    while (angle < -180.0f) angle += 360.0f;
    return angle;
}

// applyHomeOffset method removed - now handled by HomePositionManager

void OrientationEstimator::applyAxisMapping(float &pitch, float &roll, float &yaw) {
    // Store original values for mapping
    float originalPitch = pitch;
    float originalRoll = roll;
    float originalYaw = yaw;
    
    // Apply axis mapping and inversion
    float mappedPitch = (IMU_PITCH_AXIS == X_AXIS) ? originalRoll : 
                       ((IMU_PITCH_AXIS == Y_AXIS) ? originalPitch : originalYaw);
    float mappedRoll = (IMU_ROLL_AXIS == X_AXIS) ? originalRoll : 
                      ((IMU_ROLL_AXIS == Y_AXIS) ? originalPitch : originalYaw);
    float mappedYaw = (IMU_YAW_AXIS == X_AXIS) ? originalRoll : 
                     ((IMU_YAW_AXIS == Y_AXIS) ? originalPitch : originalYaw);
    
    // Apply inversion flags
    pitch = mappedPitch * IMU_INVERT_PITCH;
    roll = mappedRoll * IMU_INVERT_ROLL;
    yaw = mappedYaw * IMU_INVERT_YAW;
}

OrientationData OrientationEstimator::getOrientationData() const {
    return {_pitch, _roll, _yaw};
}

void OrientationEstimator::applyCalibrationMatrix(float& ax, float& ay, float& az,
                                                  float& gx, float& gy, float& gz,
                                                  const float matrix[3][3]) {
    // Apply rotation matrix to accelerometer data
    float ax_new = matrix[0][0] * ax + matrix[0][1] * ay + matrix[0][2] * az;
    float ay_new = matrix[1][0] * ax + matrix[1][1] * ay + matrix[1][2] * az;
    float az_new = matrix[2][0] * ax + matrix[2][1] * ay + matrix[2][2] * az;

    // Apply rotation matrix to gyroscope data
    float gx_new = matrix[0][0] * gx + matrix[0][1] * gy + matrix[0][2] * gz;
    float gy_new = matrix[1][0] * gx + matrix[1][1] * gy + matrix[1][2] * gz;
    float gz_new = matrix[2][0] * gx + matrix[2][1] * gy + matrix[2][2] * gz;

    // Update values
    ax = ax_new;
    ay = ay_new;
    az = az_new;
    gx = gx_new;
    gy = gy_new;
    gz = gz_new;
}

void OrientationEstimator::loadCalibration(const UserCalibrationData* calibData) {
    if (!calibData) {
        LOG_WARNING("Attempted to load null calibration data");
        return;
    }

    // Copy rotation matrices
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            _calibration_left_to_head[i][j] = calibData->rotation_left_to_head[i][j];
            _calibration_right_to_head[i][j] = calibData->rotation_right_to_head[i][j];
        }
    }

    _calibrationLoaded = true;
    LOG_INFO("Motion-based calibration loaded successfully");
}
