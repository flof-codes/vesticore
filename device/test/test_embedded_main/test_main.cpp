#include <unity.h>
#include <Arduino.h>

// Forward declarations for all test functions
void test_basic_embedded_functionality(void);
void test_arduino_timing(void);
void test_imu_hardware_initialization(void);
void test_imu_sensor_reading(void);
void test_imu_sampling_rate_performance(void);
void test_imu_dual_sensor_synchronization(void);
void test_imu_calibration_procedure(void);
void test_imu_temperature_compensation(void);
void test_imu_power_consumption(void);
void test_data_tracker_high_frequency_performance(void);
void test_data_tracker_memory_allocation(void);
void test_data_tracker_concurrent_operations(void);
void test_data_tracker_metadata_handling(void);
void test_data_tracker_phase_transition_performance(void);
void test_data_tracker_export_performance(void);
void test_data_tracker_real_time_streaming(void);
void test_arduino_json_library_basic_functionality(void);
void test_exercise_config_json_parsing(void);
void test_exercise_config_memory_usage(void);
void test_json_exercise_command_execution(void);
void test_large_json_handling(void);
void test_json_error_handling(void);
void test_multiple_exercise_modes(void);
void test_json_string_escaping(void);
void test_event_based_transitions(void);
void test_concurrent_json_operations(void);
void test_multi_imu_hardware_initialization(void);
void test_multi_imu_dual_sensor_communication(void);
void test_multi_imu_extended_data_reading(void);
void test_multi_imu_sampling_rate_performance(void);
void test_multi_imu_synchronization_accuracy(void);
void test_multi_imu_frequency_configuration(void);
void test_multi_imu_concurrent_operations(void);
void test_multi_imu_error_recovery(void);
void test_multi_imu_memory_stability(void);
void test_multi_imu_availability_tracking(void);
void test_multi_imu_single_sensor_operation(void);
void test_multi_imu_fault_tolerance(void);

// Main setup function - runs all tests
void setup() {
    // Initialize serial with longer timeout
    Serial.begin(921600);
    unsigned long start = millis();
    while (!Serial && (millis() - start < 5000)) {
        delay(10);
    }
    
    delay(2000); // Wait for serial connection to stabilize
    
    Serial.println("\n\n");
    Serial.println("=====================================");
    Serial.println("=== VestiCore Embedded Test Suite ===");
    Serial.println("=====================================");
    Serial.println();
    
    UNITY_BEGIN();
    
    // Basic tests
    Serial.println("\n--- Basic Functionality Tests ---");
    RUN_TEST(test_basic_embedded_functionality);
    RUN_TEST(test_arduino_timing);
    
    #ifndef UNIT_TEST_BUILD
    // Only run hardware tests on actual hardware
    
    // IMU Hardware tests
    Serial.println("\n--- IMU Hardware Tests ---");
    RUN_TEST(test_imu_hardware_initialization);
    RUN_TEST(test_imu_sensor_reading);
    RUN_TEST(test_imu_sampling_rate_performance);
    RUN_TEST(test_imu_dual_sensor_synchronization);
    RUN_TEST(test_imu_calibration_procedure);
    RUN_TEST(test_imu_temperature_compensation);
    RUN_TEST(test_imu_power_consumption);
    
    // Data Tracker Performance tests
    Serial.println("\n--- Data Tracker Performance Tests ---");
    RUN_TEST(test_data_tracker_high_frequency_performance);
    RUN_TEST(test_data_tracker_memory_allocation);
    RUN_TEST(test_data_tracker_concurrent_operations);
    RUN_TEST(test_data_tracker_metadata_handling);
    RUN_TEST(test_data_tracker_phase_transition_performance);
    RUN_TEST(test_data_tracker_export_performance);
    RUN_TEST(test_data_tracker_real_time_streaming);
    
    // JSON Exercise Integration tests
    Serial.println("\n--- JSON Exercise Integration Tests ---");
    RUN_TEST(test_arduino_json_library_basic_functionality);
    RUN_TEST(test_exercise_config_json_parsing);
    RUN_TEST(test_exercise_config_memory_usage);
    RUN_TEST(test_json_exercise_command_execution);
    RUN_TEST(test_large_json_handling);
    RUN_TEST(test_json_error_handling);
    RUN_TEST(test_multiple_exercise_modes);
    RUN_TEST(test_json_string_escaping);
    RUN_TEST(test_event_based_transitions);
    RUN_TEST(test_concurrent_json_operations);
    
    // MultiIMU Integration tests
    Serial.println("\n--- MultiIMU Integration Tests ---");
    RUN_TEST(test_multi_imu_hardware_initialization);
    RUN_TEST(test_multi_imu_dual_sensor_communication);
    RUN_TEST(test_multi_imu_extended_data_reading);
    RUN_TEST(test_multi_imu_sampling_rate_performance);
    RUN_TEST(test_multi_imu_synchronization_accuracy);
    RUN_TEST(test_multi_imu_frequency_configuration);
    RUN_TEST(test_multi_imu_concurrent_operations);
    RUN_TEST(test_multi_imu_error_recovery);
    RUN_TEST(test_multi_imu_memory_stability);
    RUN_TEST(test_multi_imu_availability_tracking);
    RUN_TEST(test_multi_imu_single_sensor_operation);
    RUN_TEST(test_multi_imu_fault_tolerance);
    #endif
    
    Serial.println("\n=====================================");
    UNITY_END();
    
    Serial.println("\nTest suite completed!");
}

void loop() {
    // Tests run once in setup()
    delay(1000);
}

// Include all test implementations
#include "test_basic.inc"
#include "test_imu_hardware.inc"
#include "test_data_tracker_performance.inc"
#include "test_json_exercise_integration.inc"
#include "test_multi_imu.inc"