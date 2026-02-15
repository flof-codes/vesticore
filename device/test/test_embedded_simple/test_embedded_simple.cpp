#include <unity.h>
#include <Arduino.h>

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

void setup() {
    Serial.begin(921600);
    while (!Serial) {
        delay(10);
    }
    
    delay(2000); // Wait for serial connection
    
    Serial.println("=== Embedded Test Infrastructure ===");
    
    UNITY_BEGIN();
    
    RUN_TEST(test_basic_embedded_functionality);
    RUN_TEST(test_arduino_timing);
    
    UNITY_END();
}

void loop() {
    // Tests run once in setup()
    delay(1000);
}