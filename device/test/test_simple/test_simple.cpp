#include <unity.h>

void test_basic_functionality(void) {
    TEST_ASSERT_EQUAL(4, 2 + 2);
}

void test_float_operations(void) {
    TEST_ASSERT_FLOAT_WITHIN(0.01, 3.14, 22.0/7.0);
}

int main() {
    UNITY_BEGIN();
    
    RUN_TEST(test_basic_functionality);
    RUN_TEST(test_float_operations);
    
    return UNITY_END();
}