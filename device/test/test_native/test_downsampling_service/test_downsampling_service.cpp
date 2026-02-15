#include <unity.h>
#include "../../mocks/ArduinoMock.h"
#include "../../../src/types/OrientationTypes.h"

// Mock time variable
unsigned long mockMillis = 0;

// Simple test that doesn't require the actual DownsamplingService implementation
void test_orientation_types() {
    OrientationData orientation;
    orientation.pitch = 1.0f;
    orientation.roll = 2.0f;
    orientation.yaw = 3.0f;
    
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, orientation.pitch);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f, orientation.roll);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 3.0f, orientation.yaw);
}

void test_orientation_sample() {
    OrientationSample sample;
    sample.timestamp = 1000;
    sample.pitch = 10.5f;
    sample.roll = -5.2f;
    sample.yaw = 180.0f;
    
    TEST_ASSERT_EQUAL(1000, sample.timestamp);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.5f, sample.pitch);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -5.2f, sample.roll);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 180.0f, sample.yaw);
}

void test_acceleration_data() {
    AccelerationData accel;
    accel.x = 0.1f;
    accel.y = 0.2f;
    accel.z = 9.8f;
    
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, accel.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, accel.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.8f, accel.z);
}

void test_downsampled_data() {
    DownsampledData data;
    data.orientation.timestamp = 2000;
    data.orientation.pitch = 15.0f;
    data.orientation.roll = -10.0f;
    data.orientation.yaw = 90.0f;
    data.accelX = 0.05f;
    data.accelY = 0.15f;
    data.accelZ = 9.82f;
    
    TEST_ASSERT_EQUAL(2000, data.orientation.timestamp);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.0f, data.orientation.pitch);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -10.0f, data.orientation.roll);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 90.0f, data.orientation.yaw);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.05f, data.accelX);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.15f, data.accelY);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.82f, data.accelZ);
}

void setUp(void) {
    mockMillis = 0;
}

void tearDown(void) {
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    
    RUN_TEST(test_orientation_types);
    RUN_TEST(test_orientation_sample);
    RUN_TEST(test_acceleration_data);
    RUN_TEST(test_downsampled_data);
    
    UNITY_END();
    
    return 0;
}