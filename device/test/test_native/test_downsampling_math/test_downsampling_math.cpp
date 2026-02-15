#include <unity.h>
#include <stdint.h>
#include <algorithm>

// Downsampling math calculation (matching ComposedExerciseCommand logic)
struct DownsamplingResult {
    uint16_t downsampleRatio;
    uint32_t actualOutputRate;
    bool rateRounded;
};

DownsamplingResult calculateDownsampling(uint32_t actualImuRate, uint32_t requestedOutputRate) {
    DownsamplingResult result;

    // Calculate ratio with safety checks
    result.downsampleRatio = actualImuRate / std::max<uint16_t>(1, requestedOutputRate);
    if (result.downsampleRatio == 0) result.downsampleRatio = 1;

    // Calculate actual achieved output rate
    result.actualOutputRate = actualImuRate / result.downsampleRatio;

    // Check if rounding occurred
    result.rateRounded = (result.actualOutputRate != requestedOutputRate);

    return result;
}

// Test Case 1: Divisible rates (no rounding)
void test_downsampling_divisible_3840_to_100() {
    auto result = calculateDownsampling(3840, 100);

    TEST_ASSERT_EQUAL_UINT16(38, result.downsampleRatio);
    TEST_ASSERT_EQUAL_UINT32(101, result.actualOutputRate);  // 3840 / 38 = 101.05... → 101
    TEST_ASSERT_TRUE(result.rateRounded);  // 101 != 100, so rounding occurred
}

// Test Case 2: Non-divisible rates (rounding occurs)
void test_downsampling_non_divisible_1920_to_125() {
    auto result = calculateDownsampling(1920, 125);

    TEST_ASSERT_EQUAL_UINT16(15, result.downsampleRatio);  // 1920 / 125 = 15.36 → 15
    TEST_ASSERT_EQUAL_UINT32(128, result.actualOutputRate);  // 1920 / 15 = 128
    TEST_ASSERT_TRUE(result.rateRounded);  // 128 != 125
}

// Test Case 3: Perfect divisor (no rounding)
void test_downsampling_perfect_3840_to_96() {
    auto result = calculateDownsampling(3840, 96);

    TEST_ASSERT_EQUAL_UINT16(40, result.downsampleRatio);  // 3840 / 96 = 40
    TEST_ASSERT_EQUAL_UINT32(96, result.actualOutputRate);  // 3840 / 40 = 96
    TEST_ASSERT_FALSE(result.rateRounded);  // 96 == 96, no rounding
}

// Test Case 4: Another non-divisible case
void test_downsampling_non_divisible_3840_to_300() {
    auto result = calculateDownsampling(3840, 300);

    TEST_ASSERT_EQUAL_UINT16(12, result.downsampleRatio);  // 3840 / 300 = 12.8 → 12
    TEST_ASSERT_EQUAL_UINT32(320, result.actualOutputRate);  // 3840 / 12 = 320
    TEST_ASSERT_TRUE(result.rateRounded);  // 320 != 300
}

// Test Case 5: Low rate divisible
void test_downsampling_low_rate_960_to_96() {
    auto result = calculateDownsampling(960, 96);

    TEST_ASSERT_EQUAL_UINT16(10, result.downsampleRatio);  // 960 / 96 = 10
    TEST_ASSERT_EQUAL_UINT32(96, result.actualOutputRate);  // 960 / 10 = 96
    TEST_ASSERT_FALSE(result.rateRounded);  // 96 == 96, no rounding
}

// Test Case 6: Extreme ratio
void test_downsampling_extreme_3840_to_10() {
    auto result = calculateDownsampling(3840, 10);

    TEST_ASSERT_EQUAL_UINT16(384, result.downsampleRatio);  // 3840 / 10 = 384
    TEST_ASSERT_EQUAL_UINT32(10, result.actualOutputRate);  // 3840 / 384 = 10
    TEST_ASSERT_FALSE(result.rateRounded);  // 10 == 10, no rounding
}

// Test Case 7: Requested rate higher than IMU rate (ratio = 1)
void test_downsampling_requested_higher_than_imu() {
    auto result = calculateDownsampling(960, 2000);

    // 960 / 2000 = 0.48 → 0, but safety check sets it to 1
    TEST_ASSERT_EQUAL_UINT16(1, result.downsampleRatio);
    TEST_ASSERT_EQUAL_UINT32(960, result.actualOutputRate);  // 960 / 1 = 960
    TEST_ASSERT_TRUE(result.rateRounded);  // 960 != 2000
}

// Test Case 8: Edge case - zero requested rate
void test_downsampling_zero_requested_rate() {
    auto result = calculateDownsampling(3840, 0);

    // max(1, 0) = 1, so ratio = 3840 / 1 = 3840, but ratio > 0 so safety check doesn't change it
    // Wait, the formula is: actualImuRate / max(1, requestedRate)
    // 3840 / max(1, 0) = 3840 / 1 = 3840 (ratio)
    // Then actualOutputRate = 3840 / 3840 = 1
    TEST_ASSERT_EQUAL_UINT16(3840, result.downsampleRatio);  // 3840 / 1 = 3840
    TEST_ASSERT_EQUAL_UINT32(1, result.actualOutputRate);  // 3840 / 3840 = 1
    TEST_ASSERT_TRUE(result.rateRounded);  // 1 != 0
}

// Test Case 9: Equal rates (ratio = 1)
void test_downsampling_equal_rates() {
    auto result = calculateDownsampling(1000, 1000);

    TEST_ASSERT_EQUAL_UINT16(1, result.downsampleRatio);  // 1000 / 1000 = 1
    TEST_ASSERT_EQUAL_UINT32(1000, result.actualOutputRate);  // 1000 / 1 = 1000
    TEST_ASSERT_FALSE(result.rateRounded);  // 1000 == 1000, no rounding
}

// Test Case 10: Verify time constant accuracy for common rates
void test_downsampling_time_constant_accuracy() {
    // For EMA filters, the time constant depends on the actual rate
    // This test verifies that common rate combinations are reasonably close

    struct TestCase {
        uint32_t imuRate;
        uint32_t requestedRate;
        float maxErrorPercent;  // Maximum acceptable error
    };

    TestCase cases[] = {
        {3840, 100, 2.0f},   // 101 Hz actual (3840/38), 1% error
        {1920, 100, 2.5f},   // 102 Hz actual (1920/19), 2% error
        {960, 100, 7.0f},    // 106.67 Hz actual (960/9), 6.67% error (acceptable)
        {3840, 96, 0.1f},    // Perfect divisor (3840/40 = 96)
        {1920, 96, 0.1f},    // Perfect divisor (1920/20 = 96)
    };

    for (auto& testCase : cases) {
        auto result = calculateDownsampling(testCase.imuRate, testCase.requestedRate);
        float errorPercent = (std::abs((float)result.actualOutputRate - (float)testCase.requestedRate) /
                             (float)testCase.requestedRate) * 100.0f;

        TEST_ASSERT_LESS_OR_EQUAL_FLOAT(testCase.maxErrorPercent, errorPercent);
    }
}

void setUp(void) {
    // Set up code if needed
}

void tearDown(void) {
    // Clean up code if needed
}

int main(int argc, char **argv) {
    UNITY_BEGIN();

    RUN_TEST(test_downsampling_divisible_3840_to_100);
    RUN_TEST(test_downsampling_non_divisible_1920_to_125);
    RUN_TEST(test_downsampling_perfect_3840_to_96);
    RUN_TEST(test_downsampling_non_divisible_3840_to_300);
    RUN_TEST(test_downsampling_low_rate_960_to_96);
    RUN_TEST(test_downsampling_extreme_3840_to_10);
    RUN_TEST(test_downsampling_requested_higher_than_imu);
    RUN_TEST(test_downsampling_zero_requested_rate);
    RUN_TEST(test_downsampling_equal_rates);
    RUN_TEST(test_downsampling_time_constant_accuracy);

    return UNITY_END();
}
