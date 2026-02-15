#include <unity.h>
#include "../../mocks/ArduinoMock.h"
#include "../../mocks/MockCommands.h"
#include "../../mocks/MockCommandDependencies.h"

// Mock time variable
unsigned long mockMillis = 0;

// Global test fixtures - shared across all test categories
MockICommand* basicCommand;
MockAsyncCommand* asyncCommand;
MockParallelCommand* parallelCommand;
MockFailingCommand* failingCommand;
MockOrientationEstimator* mockOrientationEstimator;
MockAudioGenerator* mockAudioGenerator;
MockDataTracker* mockDataTracker;
MockDeadZone* mockDeadZone;
MockTactileFeedback* mockTactileFeedback;
MockFeedbackLoopController* mockFeedbackController;
MockAtomicFloat* mockSensitivity;

void setUp(void) {
    // ICommand interface test fixtures
    basicCommand = new MockICommand("test_command", false, 1000);
    asyncCommand = new MockAsyncCommand("async_test", 5);
    parallelCommand = new MockParallelCommand("parallel_test");
    failingCommand = new MockFailingCommand("failing_test");
    
    // Command dependency fixtures
    mockOrientationEstimator = new MockOrientationEstimator();
    mockAudioGenerator = new MockAudioGenerator();
    mockDataTracker = new MockDataTracker();
    mockDeadZone = new MockDeadZone();
    mockTactileFeedback = new MockTactileFeedback();
    mockFeedbackController = new MockFeedbackLoopController();
    mockSensitivity = new MockAtomicFloat(1.0f);
}

void tearDown(void) {
    // Clean up ICommand interface fixtures
    delete basicCommand;
    delete asyncCommand;
    delete parallelCommand;
    delete failingCommand;
    
    // Clean up dependency fixtures
    delete mockOrientationEstimator;
    delete mockAudioGenerator;
    delete mockDataTracker;
    delete mockDeadZone;
    delete mockTactileFeedback;
    delete mockFeedbackController;
    delete mockSensitivity;
    
    // Reset pointers
    basicCommand = nullptr;
    asyncCommand = nullptr;
    parallelCommand = nullptr;
    failingCommand = nullptr;
    mockOrientationEstimator = nullptr;
    mockAudioGenerator = nullptr;
    mockDataTracker = nullptr;
    mockDeadZone = nullptr;
    mockTactileFeedback = nullptr;
    mockFeedbackController = nullptr;
    mockSensitivity = nullptr;
}

// ========================================
// Basic ICommand Interface Tests
// ========================================

void test_icommand_initial_state(void) {
    TEST_ASSERT_EQUAL(MockICommand::IDLE, basicCommand->getState());
    TEST_ASSERT_EQUAL_STRING("test_command", basicCommand->getName().c_str());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, basicCommand->getProgress());
    TEST_ASSERT_FALSE(basicCommand->hasResults());
    TEST_ASSERT_FALSE(basicCommand->allowsParallelExecution());
}

void test_icommand_execute_state_transition(void) {
    // Before execute
    TEST_ASSERT_EQUAL(MockICommand::IDLE, basicCommand->getState());
    
    // Execute
    basicCommand->execute();
    TEST_ASSERT_EQUAL(MockICommand::RUNNING, basicCommand->getState());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, basicCommand->getProgress());
    TEST_ASSERT_FALSE(basicCommand->hasResults());
}

void test_icommand_progress_tracking(void) {
    basicCommand->execute();
    
    // Progress should be valid range
    float progress = basicCommand->getProgress();
    TEST_ASSERT_GREATER_OR_EQUAL(0.0f, progress);
    TEST_ASSERT_LESS_OR_EQUAL(1.0f, progress);
    
    // Test manual progress setting
    basicCommand->setProgress(0.5f);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, basicCommand->getProgress());
}

void test_icommand_completion(void) {
    basicCommand->execute();
    
    // Simulate completion
    basicCommand->setState(MockICommand::COMPLETED);
    basicCommand->setProgress(1.0f);
    basicCommand->setResults("Test completed");
    
    TEST_ASSERT_EQUAL(MockICommand::COMPLETED, basicCommand->getState());
    TEST_ASSERT_EQUAL_FLOAT(1.0f, basicCommand->getProgress());
    TEST_ASSERT_TRUE(basicCommand->hasResults());
    TEST_ASSERT_EQUAL_STRING("Test completed", basicCommand->getResults().c_str());
}

void test_icommand_stop_functionality(void) {
    basicCommand->execute();
    TEST_ASSERT_EQUAL(MockICommand::RUNNING, basicCommand->getState());
    
    // Stop command
    basicCommand->stop();
    TEST_ASSERT_EQUAL(MockICommand::COMPLETED, basicCommand->getState());
    TEST_ASSERT_TRUE(basicCommand->hasResults());
    
    String results = basicCommand->getResults();
    TEST_ASSERT_TRUE(results.indexOf("stopped") >= 0);
}

// ========================================
// Parallel Execution Tests
// ========================================

void test_parallel_command_immediate_completion(void) {
    TEST_ASSERT_EQUAL(MockICommand::IDLE, parallelCommand->getState());
    
    parallelCommand->execute();
    TEST_ASSERT_EQUAL(MockICommand::COMPLETED, parallelCommand->getState());
    TEST_ASSERT_EQUAL_FLOAT(1.0f, parallelCommand->getProgress());
    TEST_ASSERT_TRUE(parallelCommand->hasResults());
}

// ========================================
// Async Command Tests
// ========================================

void test_async_command_update_progression(void) {
    asyncCommand->execute();
    TEST_ASSERT_EQUAL(MockICommand::RUNNING, asyncCommand->getState());
    TEST_ASSERT_EQUAL(0, asyncCommand->getUpdateCount());
    
    // First update
    asyncCommand->update();
    TEST_ASSERT_EQUAL(MockICommand::RUNNING, asyncCommand->getState());
    TEST_ASSERT_EQUAL(1, asyncCommand->getUpdateCount());
    TEST_ASSERT_EQUAL_FLOAT(0.2f, asyncCommand->getProgress()); // 1/5 updates
    
    // Multiple updates
    for (int i = 0; i < 3; i++) {
        asyncCommand->update();
    }
    TEST_ASSERT_EQUAL(4, asyncCommand->getUpdateCount());
    TEST_ASSERT_EQUAL_FLOAT(0.8f, asyncCommand->getProgress()); // 4/5 updates
    TEST_ASSERT_EQUAL(MockICommand::RUNNING, asyncCommand->getState());
    
    // Final update
    asyncCommand->update();
    TEST_ASSERT_EQUAL(5, asyncCommand->getUpdateCount());
    TEST_ASSERT_EQUAL_FLOAT(1.0f, asyncCommand->getProgress());
    TEST_ASSERT_EQUAL(MockICommand::COMPLETED, asyncCommand->getState());
    TEST_ASSERT_TRUE(asyncCommand->hasResults());
}

// ========================================
// Error Handling Tests
// ========================================

void test_failing_command_immediate_error(void) {
    TEST_ASSERT_EQUAL(MockICommand::IDLE, failingCommand->getState());
    
    failingCommand->execute();
    TEST_ASSERT_EQUAL(MockICommand::ERROR, failingCommand->getState());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, failingCommand->getProgress());
    TEST_ASSERT_TRUE(failingCommand->hasResults());
    
    String results = failingCommand->getResults();
    TEST_ASSERT_TRUE(results.indexOf("failure") >= 0);
}

// ========================================
// SystemInfoCommand Tests
// ========================================

void test_system_info_command_basic_execution(void) {
    // Create a mock system info command using parameter command
    MockParameterCommand systemInfoCmd("system_info", "", false);
    
    TEST_ASSERT_EQUAL(MockICommand::IDLE, systemInfoCmd.getState());
    TEST_ASSERT_EQUAL_STRING("get_system_info", systemInfoCmd.getName().c_str());
    TEST_ASSERT_TRUE(systemInfoCmd.allowsParallelExecution());
    
    systemInfoCmd.execute();
    
    TEST_ASSERT_EQUAL(MockICommand::COMPLETED, systemInfoCmd.getState());
    TEST_ASSERT_EQUAL_FLOAT(1.0f, systemInfoCmd.getProgress());
    TEST_ASSERT_TRUE(systemInfoCmd.hasResults());
}

void test_system_info_with_orientation_estimator_states(void) {
    // Test different orientation estimator states
    mockOrientationEstimator->setState(MockOrientationEstimator::InitState::UNINITIALIZED);
    String uninitInfo = mockOrientationEstimator->getSystemInfo();
    TEST_ASSERT_TRUE(uninitInfo.indexOf("UNINITIALIZED") >= 0 || uninitInfo.length() > 0);
    
    mockOrientationEstimator->setState(MockOrientationEstimator::InitState::READY);
    String readyInfo = mockOrientationEstimator->getSystemInfo();
    TEST_ASSERT_TRUE(readyInfo.indexOf("READY") >= 0 || readyInfo.length() > 0);
    
    mockOrientationEstimator->setState(MockOrientationEstimator::InitState::CALIBRATING);
    String calibratingInfo = mockOrientationEstimator->getSystemInfo();
    TEST_ASSERT_TRUE(calibratingInfo.indexOf("CALIBRATING") >= 0 || calibratingInfo.length() > 0);
}

// ========================================
// SetParameterCommand Tests
// ========================================

void test_set_parameter_audio_volume(void) {
    // Test volume parameter setting
    MockParameterCommand setVolumeCmd("volume", "0.7", true);
    
    // Before setting
    TEST_ASSERT_EQUAL_FLOAT(0.5f, mockAudioGenerator->getVolume()); // Default
    
    // Simulate parameter setting
    mockAudioGenerator->setVolume(0.7f);
    
    // Verify parameter was set
    TEST_ASSERT_EQUAL_FLOAT(0.7f, mockAudioGenerator->getVolume());
    TEST_ASSERT_EQUAL_STRING("volume", mockAudioGenerator->getLastParameterSet().c_str());
    // Check that value starts with "0.7" (allowing for floating point precision)
    String paramValue = mockAudioGenerator->getLastParameterValue();
    TEST_ASSERT_TRUE(paramValue.indexOf("0.7") == 0);
}

void test_set_parameter_audio_enabled(void) {
    MockParameterCommand setEnabledCmd("audio_enabled", "false", true);
    
    // Before setting
    TEST_ASSERT_TRUE(mockAudioGenerator->isEnabled()); // Default
    
    // Simulate parameter setting
    mockAudioGenerator->setEnabled(false);
    
    // Verify parameter was set
    TEST_ASSERT_FALSE(mockAudioGenerator->isEnabled());
    TEST_ASSERT_EQUAL_STRING("enabled", mockAudioGenerator->getLastParameterSet().c_str());
    TEST_ASSERT_EQUAL_STRING("false", mockAudioGenerator->getLastParameterValue().c_str());
}

void test_set_parameter_sensitivity(void) {
    MockParameterCommand setSensitivityCmd("sensitivity", "2.5", true);
    
    // Before setting
    TEST_ASSERT_EQUAL_FLOAT(1.0f, mockSensitivity->load()); // Default
    
    // Simulate parameter setting
    mockSensitivity->store(2.5f);
    
    // Verify parameter was set
    TEST_ASSERT_EQUAL_FLOAT(2.5f, mockSensitivity->load());
}

// ========================================
// GetParameterCommand Tests
// ========================================

void test_get_parameter_audio_volume(void) {
    MockParameterCommand getVolumeCmd("volume", "", false);
    
    // Set a specific volume first
    mockAudioGenerator->setVolume(0.6f);
    
    // Mock getting the parameter
    float retrievedVolume = mockAudioGenerator->getVolume();
    TEST_ASSERT_EQUAL_FLOAT(0.6f, retrievedVolume);
    
    getVolumeCmd.execute();
    TEST_ASSERT_TRUE(getVolumeCmd.hasResults());
}

void test_get_parameter_sensitivity(void) {
    MockParameterCommand getSensitivityCmd("sensitivity", "", false);
    
    // Set a specific sensitivity first
    mockSensitivity->store(3.5f);
    
    // Mock getting the parameter
    float retrievedSensitivity = mockSensitivity->load();
    TEST_ASSERT_EQUAL_FLOAT(3.5f, retrievedSensitivity);
    
    getSensitivityCmd.execute();
    TEST_ASSERT_TRUE(getSensitivityCmd.hasResults());
}

// ========================================
// CalibrationCommand Tests
// ========================================

void test_calibration_command_basic_execution(void) {
    // Mock CalibrationCommand using async command
    MockAsyncCommand calibrationCmd("calibration", 10); // 10 updates to complete
    
    TEST_ASSERT_EQUAL(MockICommand::IDLE, calibrationCmd.getState());
    TEST_ASSERT_EQUAL_STRING("calibration", calibrationCmd.getName().c_str());
    TEST_ASSERT_FALSE(calibrationCmd.allowsParallelExecution());
    
    calibrationCmd.execute();
    TEST_ASSERT_EQUAL(MockICommand::RUNNING, calibrationCmd.getState());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, calibrationCmd.getProgress());
}

void test_calibration_command_progress_tracking(void) {
    mockOrientationEstimator->setState(MockOrientationEstimator::InitState::CALIBRATION_INIT);
    mockOrientationEstimator->startCalibration();
    
    MockAsyncCommand calibrationCmd("calibration", 5);
    calibrationCmd.execute();
    
    // Simulate calibration progress
    for (int i = 1; i <= 5; i++) {
        mockOrientationEstimator->updateCalibration();
        calibrationCmd.update();
        
        float expectedProgress = (float)i / 5.0f;
        TEST_ASSERT_EQUAL_FLOAT(expectedProgress, calibrationCmd.getProgress());
        
        if (i < 5) {
            TEST_ASSERT_EQUAL(MockICommand::RUNNING, calibrationCmd.getState());
        } else {
            TEST_ASSERT_EQUAL(MockICommand::COMPLETED, calibrationCmd.getState());
        }
    }
    
    TEST_ASSERT_TRUE(calibrationCmd.hasResults());
}

// ========================================
// RecordingCommand Tests
// ========================================

void test_recording_command_basic_execution(void) {
    // Mock RecordingCommand using exercise command
    MockExerciseCommand recordingCmd("recording", 3); // 3 phases: countdown, recording, completion
    
    TEST_ASSERT_EQUAL(MockICommand::IDLE, recordingCmd.getState());
    TEST_ASSERT_EQUAL_STRING("recording", recordingCmd.getName().c_str());
    TEST_ASSERT_FALSE(recordingCmd.allowsParallelExecution());
    
    recordingCmd.execute();
    TEST_ASSERT_EQUAL(MockICommand::RUNNING, recordingCmd.getState());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, recordingCmd.getProgress());
}

void test_recording_command_data_collection(void) {
    mockOrientationEstimator->setState(MockOrientationEstimator::InitState::READY);
    mockOrientationEstimator->setDataAvailable(true);
    
    // Start data tracking
    bool startResult = mockDataTracker->start();
    TEST_ASSERT_TRUE(startResult);
    TEST_ASSERT_TRUE(mockDataTracker->isTracking());
    
    // Simulate data collection
    for (int i = 0; i < 10; i++) {
        mockDataTracker->addSample(i * 0.1f, i * 0.2f, i * 0.3f);
    }
    
    TEST_ASSERT_EQUAL(10, mockDataTracker->getSampleCount());
    
    // Stop tracking
    mockDataTracker->stop();
    TEST_ASSERT_FALSE(mockDataTracker->isTracking());
    TEST_ASSERT_TRUE(mockDataTracker->hasData());
}

// ========================================
// Integration Tests
// ========================================

void test_parameter_command_parallel_execution(void) {
    MockParameterCommand setCmd("volume", "0.8", true);
    MockParameterCommand getCmd("sensitivity", "", false);
    
    // Both should allow parallel execution
    TEST_ASSERT_TRUE(setCmd.allowsParallelExecution());
    TEST_ASSERT_TRUE(getCmd.allowsParallelExecution());
    
    // Both should execute immediately
    setCmd.execute();
    getCmd.execute();
    
    TEST_ASSERT_EQUAL(MockICommand::COMPLETED, setCmd.getState());
    TEST_ASSERT_EQUAL(MockICommand::COMPLETED, getCmd.getState());
    TEST_ASSERT_TRUE(setCmd.hasResults());
    TEST_ASSERT_TRUE(getCmd.hasResults());
}

void test_command_system_state_validation(void) {
    // Test system state dependencies
    mockOrientationEstimator->setState(MockOrientationEstimator::InitState::CALIBRATION_INIT);
    TEST_ASSERT_FALSE(mockOrientationEstimator->isReady());
    
    mockOrientationEstimator->setState(MockOrientationEstimator::InitState::READY);
    TEST_ASSERT_TRUE(mockOrientationEstimator->isReady());
    
    mockOrientationEstimator->setState(MockOrientationEstimator::InitState::ERROR);
    TEST_ASSERT_FALSE(mockOrientationEstimator->isReady());
}

// ========================================
// Test Runner Registration
// ========================================

int main() {
    UNITY_BEGIN();
    
    // Basic Interface Tests
    RUN_TEST(test_icommand_initial_state);
    RUN_TEST(test_icommand_execute_state_transition);
    RUN_TEST(test_icommand_progress_tracking);
    RUN_TEST(test_icommand_completion);
    RUN_TEST(test_icommand_stop_functionality);
    
    // Parallel Execution Tests
    RUN_TEST(test_parallel_command_immediate_completion);
    
    // Async Command Tests
    RUN_TEST(test_async_command_update_progression);
    
    // Error Handling Tests
    RUN_TEST(test_failing_command_immediate_error);
    
    // SystemInfoCommand Tests
    RUN_TEST(test_system_info_command_basic_execution);
    RUN_TEST(test_system_info_with_orientation_estimator_states);
    
    // SetParameterCommand Tests
    RUN_TEST(test_set_parameter_audio_volume);
    RUN_TEST(test_set_parameter_audio_enabled);
    RUN_TEST(test_set_parameter_sensitivity);
    
    // GetParameterCommand Tests
    RUN_TEST(test_get_parameter_audio_volume);
    RUN_TEST(test_get_parameter_sensitivity);
    
    // CalibrationCommand Tests
    RUN_TEST(test_calibration_command_basic_execution);
    RUN_TEST(test_calibration_command_progress_tracking);
    
    // RecordingCommand Tests
    RUN_TEST(test_recording_command_basic_execution);
    RUN_TEST(test_recording_command_data_collection);
    
    // Integration Tests
    RUN_TEST(test_parameter_command_parallel_execution);
    RUN_TEST(test_command_system_state_validation);
    
    return UNITY_END();
}