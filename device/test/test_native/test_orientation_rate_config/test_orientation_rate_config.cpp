#include <unity.h>
#include <algorithm>

// Test bias update skip factor calculation logic
// Formula: max(1, actualFreq / BIAS_UPDATE_TARGET_HZ)
// BIAS_UPDATE_TARGET_HZ = 960 Hz

#define BIAS_UPDATE_TARGET_HZ 960

uint32_t calculateBiasSkipFactor(uint32_t actualFreq) {
    return std::max(1u, actualFreq / BIAS_UPDATE_TARGET_HZ);
}

void setUp(void) {
    // This runs before each test
}

void tearDown(void) {
    // This runs after each test
}

// Test 1: Bias skip factor at 3840 Hz (default system rate)
void test_bias_skip_factor_3840hz(void) {
    uint32_t skipFactor = calculateBiasSkipFactor(3840);

    // 3840 / 960 = 4
    TEST_ASSERT_EQUAL_UINT32(4, skipFactor);
}

// Test 2: Bias skip factor at 1920 Hz
void test_bias_skip_factor_1920hz(void) {
    uint32_t skipFactor = calculateBiasSkipFactor(1920);

    // 1920 / 960 = 2
    TEST_ASSERT_EQUAL_UINT32(2, skipFactor);
}

// Test 3: Bias skip factor at 960 Hz (target rate)
void test_bias_skip_factor_960hz(void) {
    uint32_t skipFactor = calculateBiasSkipFactor(960);

    // 960 / 960 = 1
    TEST_ASSERT_EQUAL_UINT32(1, skipFactor);
}

// Test 4: Bias skip factor at 480 Hz (below target)
void test_bias_skip_factor_480hz(void) {
    uint32_t skipFactor = calculateBiasSkipFactor(480);

    // 480 / 960 = 0, but max(1, 0) = 1
    TEST_ASSERT_EQUAL_UINT32(1, skipFactor);
}

// Test 5: Bias skip factor at 240 Hz (well below target)
void test_bias_skip_factor_240hz(void) {
    uint32_t skipFactor = calculateBiasSkipFactor(240);

    // 240 / 960 = 0, but max(1, 0) = 1
    TEST_ASSERT_EQUAL_UINT32(1, skipFactor);
}

// Test 6: Bias skip factor at 100 Hz (minimum)
void test_bias_skip_factor_100hz(void) {
    uint32_t skipFactor = calculateBiasSkipFactor(100);

    // 100 / 960 = 0, but max(1, 0) = 1
    TEST_ASSERT_EQUAL_UINT32(1, skipFactor);
}

// Test 7: Verify bias update frequency remains ~960 Hz for different rates
void test_actual_bias_update_frequency(void) {
    // Test various input rates
    struct TestCase {
        uint32_t imuRate;
        uint32_t expectedSkipFactor;
        uint32_t expectedBiasRate;
    };

    TestCase testCases[] = {
        {3840, 4, 960},   // 3840 / 4 = 960 Hz
        {1920, 2, 960},   // 1920 / 2 = 960 Hz
        {960, 1, 960},    // 960 / 1 = 960 Hz
        {480, 1, 480},    // 480 / 1 = 480 Hz (below target)
        {240, 1, 240},    // 240 / 1 = 240 Hz (below target)
    };

    for (size_t i = 0; i < sizeof(testCases) / sizeof(testCases[0]); i++) {
        uint32_t skipFactor = calculateBiasSkipFactor(testCases[i].imuRate);
        uint32_t actualBiasRate = testCases[i].imuRate / skipFactor;

        TEST_ASSERT_EQUAL_UINT32(testCases[i].expectedSkipFactor, skipFactor);
        TEST_ASSERT_EQUAL_UINT32(testCases[i].expectedBiasRate, actualBiasRate);
    }
}

// Test 8: Edge case - very high rate
void test_bias_skip_factor_high_rate(void) {
    uint32_t skipFactor = calculateBiasSkipFactor(7680);

    // 7680 / 960 = 8
    TEST_ASSERT_EQUAL_UINT32(8, skipFactor);
}

// Test 9: Verify skip factor is always at least 1
void test_bias_skip_factor_minimum_value(void) {
    // Test multiple low rates
    uint32_t lowRates[] = {10, 50, 100, 200, 500, 900};

    for (size_t i = 0; i < sizeof(lowRates) / sizeof(lowRates[0]); i++) {
        uint32_t skipFactor = calculateBiasSkipFactor(lowRates[i]);

        // All should return at least 1
        TEST_ASSERT_GREATER_OR_EQUAL_UINT32(1, skipFactor);
    }
}

// Test 10: Verify integer division behavior
void test_bias_skip_factor_integer_division(void) {
    // Test rates that don't divide evenly
    struct TestCase {
        uint32_t imuRate;
        uint32_t expectedSkipFactor;
    };

    TestCase testCases[] = {
        {1000, 1},  // 1000 / 960 = 1.04... → 1
        {1500, 1},  // 1500 / 960 = 1.56... → 1
        {2000, 2},  // 2000 / 960 = 2.08... → 2
        {2500, 2},  // 2500 / 960 = 2.60... → 2
        {3000, 3},  // 3000 / 960 = 3.125 → 3
    };

    for (size_t i = 0; i < sizeof(testCases) / sizeof(testCases[0]); i++) {
        uint32_t skipFactor = calculateBiasSkipFactor(testCases[i].imuRate);
        TEST_ASSERT_EQUAL_UINT32(testCases[i].expectedSkipFactor, skipFactor);
    }
}

int main(int argc, char **argv) {
    UNITY_BEGIN();

    RUN_TEST(test_bias_skip_factor_3840hz);
    RUN_TEST(test_bias_skip_factor_1920hz);
    RUN_TEST(test_bias_skip_factor_960hz);
    RUN_TEST(test_bias_skip_factor_480hz);
    RUN_TEST(test_bias_skip_factor_240hz);
    RUN_TEST(test_bias_skip_factor_100hz);
    RUN_TEST(test_actual_bias_update_frequency);
    RUN_TEST(test_bias_skip_factor_high_rate);
    RUN_TEST(test_bias_skip_factor_minimum_value);
    RUN_TEST(test_bias_skip_factor_integer_division);

    return UNITY_END();
}
