// Basic functionality tests from test_embedded_simple

void test_basic_embedded_functionality(void) {
    TEST_ASSERT_EQUAL(4, 2 + 2);
}

void test_arduino_timing(void) {
    unsigned long start = millis();
    delay(10);
    unsigned long end = millis();
    
    // Should have delayed at least 8ms (allowing for some timing variance)
    TEST_ASSERT_GREATER_OR_EQUAL(8, end - start);
    // But shouldn't be too long (less than 20ms)
    TEST_ASSERT_LESS_THAN(20, end - start);
}