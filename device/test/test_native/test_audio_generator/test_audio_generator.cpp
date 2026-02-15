#include <unity.h>

#ifdef UNIT_TEST_BUILD
#include "../../mocks/ArduinoMock.h"
#include <cmath>
#else
#include <Arduino.h>
#endif

#ifdef UNIT_TEST_BUILD
#include "../../mocks/MockAudioGenerator.h"

// Test instance
MockAudioGenerator* audioGenerator = nullptr;

void setUp(void) {
    audioGenerator = new MockAudioGenerator();
    audioGenerator->begin();
}

void tearDown(void) {
    delete audioGenerator;
    audioGenerator = nullptr;
}

void test_audio_generator_initialization(void) {
    TEST_ASSERT_TRUE(audioGenerator->isAudioEnabled());
}

void test_audio_generator_mode_switching(void) {
    // Test LINEAR mode
    audioGenerator->setMappingMode(MockAudioMapping::LINEAR);
    TEST_ASSERT_EQUAL(MockAudioMapping::LINEAR, audioGenerator->getMappingMode());
    
    // Test CIRCULAR mode
    audioGenerator->setMappingMode(MockAudioMapping::CIRCULAR);
    TEST_ASSERT_EQUAL(MockAudioMapping::CIRCULAR, audioGenerator->getMappingMode());
    
    // Test DEADZONE mode
    audioGenerator->setMappingMode(MockAudioMapping::DEADZONE);
    TEST_ASSERT_EQUAL(MockAudioMapping::DEADZONE, audioGenerator->getMappingMode());
}

void test_audio_generator_linear_mapping(void) {
    audioGenerator->begin(); // Ensure audio is enabled
    audioGenerator->setMappingMode(MockAudioMapping::LINEAR);
    audioGenerator->setSensitivity(1.0f);
    audioGenerator->setDeadZoneSize(1.0f);
    
    // Test within deadzone - should produce no audio
    audioGenerator->updateOrientation(0.5f, 0.5f, 0.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, audioGenerator->getCurrentAmplitude());
    
    // Test outside deadzone - should produce audio
    audioGenerator->updateOrientation(2.0f, 1.5f, 0.0f);
    float amplitude = audioGenerator->getCurrentAmplitude();
    bool isEnabled = audioGenerator->isAudioEnabled();
    // Debug: amplitude should be 0.5, isEnabled should be true
    TEST_ASSERT_TRUE(isEnabled);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, amplitude);
    
    // Test roll affects balance
    audioGenerator->updateOrientation(0.0f, 2.0f, 0.0f);
    TEST_ASSERT_GREATER_THAN(0.0f, audioGenerator->getCurrentBalance());
    
    audioGenerator->updateOrientation(0.0f, -2.0f, 0.0f);
    TEST_ASSERT_LESS_THAN(0.0f, audioGenerator->getCurrentBalance());
}

void test_audio_generator_circular_mapping(void) {
    audioGenerator->begin(); // Ensure audio is enabled
    audioGenerator->setMappingMode(MockAudioMapping::CIRCULAR);
    audioGenerator->setSensitivity(1.0f);
    audioGenerator->setDeadZoneSize(1.0f);
    
    // Test center position - should be silent
    audioGenerator->updateOrientation(0.0f, 0.0f, 0.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, audioGenerator->getCurrentAmplitude());
    
    // Test equal distance in different directions
    audioGenerator->updateOrientation(2.0f, 0.0f, 0.0f);
    float amp1 = audioGenerator->getCurrentAmplitude();
    bool enabled = audioGenerator->isAudioEnabled();
    TEST_ASSERT_TRUE(enabled);
    TEST_ASSERT_TRUE(amp1 > 0.0f); // Should produce audio
    
    audioGenerator->updateOrientation(0.0f, 2.0f, 0.0f);
    float amp2 = audioGenerator->getCurrentAmplitude();
    TEST_ASSERT_TRUE(amp2 > 0.0f); // Should produce audio
    
    // Amplitude should be similar for equal distances
    TEST_ASSERT_FLOAT_WITHIN(0.1f, amp1, amp2);
    
    // Diagonal movement should produce higher amplitude
    audioGenerator->updateOrientation(1.5f, 1.5f, 0.0f);
    float ampDiagonal = audioGenerator->getCurrentAmplitude();
    TEST_ASSERT_TRUE(ampDiagonal > 0.0f); // Should produce audio
    TEST_ASSERT_TRUE(ampDiagonal > amp1);
}

void test_audio_generator_deadzone_mapping(void) {
    audioGenerator->begin(); // Ensure audio is enabled
    audioGenerator->setMappingMode(MockAudioMapping::DEADZONE);
    audioGenerator->setSensitivity(1.0f);
    audioGenerator->setDeadZoneSize(1.5f);
    
    // Test inside deadzone - silent
    audioGenerator->updateOrientation(1.0f, 1.0f, 0.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, audioGenerator->getCurrentAmplitude());
    
    // Test outside deadzone - constant amplitude
    audioGenerator->updateOrientation(2.0f, 1.0f, 0.0f);
    float amp1 = audioGenerator->getCurrentAmplitude();
    TEST_ASSERT_TRUE(amp1 > 0.0f);
    
    audioGenerator->updateOrientation(3.0f, 2.0f, 0.0f);
    float amp2 = audioGenerator->getCurrentAmplitude();
    
    // Amplitude should be constant outside deadzone
    TEST_ASSERT_FLOAT_WITHIN(0.1f, amp1, amp2);
}

void test_audio_generator_sensitivity_scaling(void) {
    audioGenerator->begin(); // Ensure audio is enabled
    audioGenerator->setMappingMode(MockAudioMapping::LINEAR);
    audioGenerator->setDeadZoneSize(0.5f);
    
    // Test normal sensitivity
    audioGenerator->setSensitivity(1.0f);
    audioGenerator->updateOrientation(0.0f, 0.5f, 0.0f); // Use smaller value to avoid clamping
    float balance1 = audioGenerator->getCurrentBalance();
    
    // Test doubled sensitivity
    audioGenerator->setSensitivity(2.0f);
    audioGenerator->updateOrientation(0.0f, 0.5f, 0.0f); // Use same value
    float balance2 = audioGenerator->getCurrentBalance();
    
    // Higher sensitivity should produce larger balance change
    TEST_ASSERT_TRUE(std::abs(balance2) > std::abs(balance1));
}

void test_audio_generator_deadzone_size_effect(void) {
    audioGenerator->begin(); // Ensure audio is enabled
    audioGenerator->setMappingMode(MockAudioMapping::LINEAR);
    audioGenerator->setSensitivity(1.0f);
    
    // Small deadzone
    audioGenerator->setDeadZoneSize(0.5f);
    audioGenerator->updateOrientation(0.7f, 0.7f, 0.0f);
    float amp1 = audioGenerator->getCurrentAmplitude();
    
    // Large deadzone
    audioGenerator->setDeadZoneSize(1.0f);
    audioGenerator->updateOrientation(0.7f, 0.7f, 0.0f);
    float amp2 = audioGenerator->getCurrentAmplitude();
    
    // Same orientation should produce audio with small deadzone but not large
    TEST_ASSERT_TRUE(amp1 > 0.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, amp2);
}

void test_audio_generator_stop_functionality(void) {
    audioGenerator->begin(); // Ensure audio is enabled
    audioGenerator->updateOrientation(2.0f, 2.0f, 0.0f);
    TEST_ASSERT_TRUE(audioGenerator->getCurrentAmplitude() > 0.0f);
    
    audioGenerator->stop();
    TEST_ASSERT_FALSE(audioGenerator->isAudioEnabled());
    
    // Should produce no audio after stop
    audioGenerator->updateOrientation(3.0f, 3.0f, 0.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, audioGenerator->getCurrentAmplitude());
}

void test_audio_generator_frequency_mapping(void) {
    audioGenerator->setMappingMode(MockAudioMapping::LINEAR);
    audioGenerator->setSensitivity(1.0f);
    audioGenerator->setDeadZoneSize(0.5f);
    
    // Test pitch affects frequency
    audioGenerator->updateOrientation(1.0f, 0.0f, 0.0f);
    float freq1 = audioGenerator->getCurrentFrequency();
    
    audioGenerator->updateOrientation(2.0f, 0.0f, 0.0f);
    float freq2 = audioGenerator->getCurrentFrequency();
    
    // Higher pitch should produce different frequency
    TEST_ASSERT_NOT_EQUAL(freq1, freq2);
}

void test_audio_generator_orientation_tracking(void) {
    float testPitch = 1.5f;
    float testRoll = -2.0f;
    float testYaw = 0.5f;
    
    audioGenerator->updateOrientation(testPitch, testRoll, testYaw);
    
    TEST_ASSERT_EQUAL_FLOAT(testPitch, audioGenerator->getLastPitch());
    TEST_ASSERT_EQUAL_FLOAT(testRoll, audioGenerator->getLastRoll());
    TEST_ASSERT_EQUAL_FLOAT(testYaw, audioGenerator->getLastYaw());
}

int main() {
    UNITY_BEGIN();
    
    RUN_TEST(test_audio_generator_initialization);
    RUN_TEST(test_audio_generator_mode_switching);
    RUN_TEST(test_audio_generator_linear_mapping);
    RUN_TEST(test_audio_generator_circular_mapping);
    RUN_TEST(test_audio_generator_deadzone_mapping);
    RUN_TEST(test_audio_generator_sensitivity_scaling);
    RUN_TEST(test_audio_generator_deadzone_size_effect);
    RUN_TEST(test_audio_generator_stop_functionality);
    RUN_TEST(test_audio_generator_frequency_mapping);
    RUN_TEST(test_audio_generator_orientation_tracking);
    
    return UNITY_END();
}

#endif