#ifndef ARDUINO_MOCK_H
#define ARDUINO_MOCK_H

// Mock Arduino.h for native testing
#ifdef UNIT_TEST_BUILD

#include <stdint.h>
#include <string>
#include <cmath>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <algorithm>
#include <cctype>

// Arduino-style String class with basic functionality
class String {
public:
    std::string str;
    
    String() = default;
    String(const char* s) : str(s) {}
    String(const std::string& s) : str(s) {}
    String(int value) : str(std::to_string(value)) {}
    String(unsigned int value) : str(std::to_string(value)) {}
    String(unsigned long value) : str(std::to_string(value)) {}
    String(float value, int decimals = 2) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(decimals) << value;
        str = oss.str();
    }
    
    // Arduino String methods
    int indexOf(const char* substr) const {
        size_t pos = str.find(substr);
        return (pos != std::string::npos) ? (int)pos : -1;
    }
    
    int indexOf(const char* substr, int start) const {
        if (start < 0 || start >= (int)str.length()) return -1;
        size_t pos = str.find(substr, start);
        return (pos != std::string::npos) ? (int)pos : -1;
    }
    
    int indexOf(char ch) const {
        size_t pos = str.find(ch);
        return (pos != std::string::npos) ? (int)pos : -1;
    }
    
    char charAt(int index) const {
        if (index < 0 || index >= (int)str.length()) return '\0';
        return str[index];
    }
    
    float toFloat() const {
        try {
            return std::stof(str);
        } catch (...) {
            return 0.0f;
        }
    }
    
    int toInt() const {
        try {
            return std::stoi(str);
        } catch (...) {
            return 0;
        }
    }
    
    void trim() {
        // Remove leading whitespace
        str.erase(str.begin(), std::find_if(str.begin(), str.end(), [](unsigned char ch) {
            return !std::isspace(ch);
        }));
        // Remove trailing whitespace
        str.erase(std::find_if(str.rbegin(), str.rend(), [](unsigned char ch) {
            return !std::isspace(ch);
        }).base(), str.end());
    }
    
    bool startsWith(const char* prefix) const {
        return str.substr(0, strlen(prefix)) == prefix;
    }
    
    bool endsWith(const char* suffix) const {
        size_t suffixLen = strlen(suffix);
        if (suffixLen > str.length()) return false;
        return str.substr(str.length() - suffixLen) == suffix;
    }
    
    String substring(int start, int end = -1) const {
        if (end == -1) end = str.length();
        return String(str.substr(start, end - start));
    }
    
    size_t length() const { return str.length(); }
    const char* c_str() const { return str.c_str(); }
    bool isEmpty() const { return str.empty(); }
    
    // Operators
    String operator+(const String& other) const {
        return String(str + other.str);
    }
    
    String operator+(const char* other) const {
        return String(str + other);
    }
    
    String& operator+=(const String& other) {
        str += other.str;
        return *this;
    }
    
    String& operator+=(const char* other) {
        str += other;
        return *this;
    }
    
    bool operator==(const String& other) const {
        return str == other.str;
    }
    
    bool operator==(const char* other) const {
        return str == other;
    }
    
    bool operator<(const String& other) const {
        return str < other.str;
    }
    
    bool operator>(const String& other) const {
        return str > other.str;
    }
    
    bool operator<=(const String& other) const {
        return str <= other.str;
    }
    
    bool operator>=(const String& other) const {
        return str >= other.str;
    }
};

// Allow const char* + String concatenation
inline String operator+(const char* lhs, const String& rhs) {
    return String(std::string(lhs) + rhs.str);
}

typedef bool boolean;
typedef uint8_t byte;

// Arduino constants
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define PI 3.1415926535897932384626433832795
#define TWO_PI 6.283185307179586476925286766559

// Mock time functions with controllable time for testing
extern unsigned long mockMillis;

inline unsigned long millis() {
    // Use mock time if set, otherwise use real time
    if (mockMillis > 0) {
        return mockMillis;
    }
    
    static bool initialized = false;
    static clock_t start_time;
    
    if (!initialized) {
        start_time = clock();
        initialized = true;
    }
    
    return (unsigned long)((clock() - start_time) * 1000 / CLOCKS_PER_SEC);
}

inline unsigned long micros() {
    return millis() * 1000;
}

inline void delay(unsigned long ms) {
    // For testing, we don't actually want to delay
    // but we can simulate time passage
}

inline void delayMicroseconds(unsigned int us) {
    // For testing, minimal delay
}

// Mock serial
class MockSerial {
public:
    void begin(unsigned long baud) {}
    void println(const char* str) { 
        std::cout << str << std::endl; 
    }
    void println(const String& str) { 
        std::cout << str.c_str() << std::endl; 
    }
    void print(const char* str) { 
        std::cout << str; 
    }
    void printf(const char* format, ...) {
        va_list args;
        va_start(args, format);
        vprintf(format, args);
        va_end(args);
    }
    operator bool() { return true; }
};

extern MockSerial Serial;

// Math functions (avoid naming conflicts)
#define arduino_sqrt(x) std::sqrt(x)
#define arduino_abs(x) std::abs(x)
inline float constrain(float x, float a, float b) {
    return (x < a) ? a : ((x > b) ? b : x);
}

template<typename T>
T min(T a, T b) { return (a < b) ? a : b; }

template<typename T>
T max(T a, T b) { return (a > b) ? a : b; }

// GPIO mock functions
inline void pinMode(int pin, int mode) {}
inline void digitalWrite(int pin, int value) {}
inline int digitalRead(int pin) { return LOW; }
inline int analogRead(int pin) { return 0; }
inline void analogWrite(int pin, int value) {}

#endif // UNIT_TEST_BUILD

#endif // ARDUINO_MOCK_H