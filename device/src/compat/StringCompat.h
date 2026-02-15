/**
 * @file StringCompat.h
 * @brief Arduino String compatibility for ESP-IDF
 *
 * Provides:
 * 1. Arduino String class using std::string internally
 * 2. StringHelper namespace with utility functions for std::string
 *
 * Usage:
 *   #include "compat/StringCompat.h"
 *
 *   // Arduino String class
 *   String msg = "Hello";
 *   msg += " World";
 *
 *   // StringHelper for std::string
 *   std::string cmd = "calibrate 123";
 *   if (StringHelper::startsWith(cmd, "calibrate ")) {
 *       int value = StringHelper::toInt(cmd.substr(10));
 *   }
 */

#ifndef STRING_COMPAT_H
#define STRING_COMPAT_H

#include <string>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <vector>

// ============================================================================
// ARDUINO STRING CLASS
// ============================================================================

// Only define String class if Arduino is not providing it
#ifndef ARDUINO

/**
 * @brief Arduino String compatibility class
 *
 * Provides Arduino String-like interface using std::string internally.
 * This allows existing code using String to work with minimal changes.
 */
class String {
private:
    std::string buffer;
    mutable size_t readPos = 0;  // For ArduinoJson read() support

public:
    // Constructors
    String() : buffer() {}
    String(const char* cstr) : buffer(cstr ? cstr : "") {}
    String(const char* cstr, size_t len) : buffer(cstr ? cstr : "", cstr ? len : 0) {}
    String(const String& str) : buffer(str.buffer) {}
    String(const std::string& str) : buffer(str) {}
    String(String&& str) noexcept : buffer(std::move(str.buffer)) {}
    String(char c) : buffer(1, c) {}

    // Numeric constructors
    String(int value, int base = 10) {
        char buf[34];
        if (base == 16) {
            snprintf(buf, sizeof(buf), "%x", value);
        } else if (base == 8) {
            snprintf(buf, sizeof(buf), "%o", value);
        } else if (base == 2) {
            if (value == 0) {
                buffer = "0";
            } else {
                char binbuf[33];
                int i = 32;
                binbuf[i] = '\0';
                unsigned int v = (unsigned int)value;
                while (v > 0 && i > 0) {
                    binbuf[--i] = (v & 1) ? '1' : '0';
                    v >>= 1;
                }
                buffer = &binbuf[i];
            }
            return;
        } else {
            snprintf(buf, sizeof(buf), "%d", value);
        }
        buffer = buf;
    }

    String(unsigned int value, int base = 10) {
        char buf[34];
        if (base == 16) {
            snprintf(buf, sizeof(buf), "%x", value);
        } else {
            snprintf(buf, sizeof(buf), "%u", value);
        }
        buffer = buf;
    }

    String(long value, int base = 10) {
        char buf[34];
        snprintf(buf, sizeof(buf), "%ld", value);
        buffer = buf;
    }

    String(unsigned long value, int base = 10) {
        char buf[34];
        snprintf(buf, sizeof(buf), "%lu", value);
        buffer = buf;
    }

    String(float value, int decimalPlaces = 2) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.*f", decimalPlaces, value);
        buffer = buf;
    }

    String(double value, int decimalPlaces = 2) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.*f", decimalPlaces, value);
        buffer = buf;
    }

    // Assignment operators
    String& operator=(const String& rhs) {
        buffer = rhs.buffer;
        return *this;
    }

    String& operator=(String&& rhs) noexcept {
        buffer = std::move(rhs.buffer);
        return *this;
    }

    String& operator=(const char* cstr) {
        buffer = cstr ? cstr : "";
        return *this;
    }

    // Concatenation operators
    String& operator+=(const String& rhs) { buffer += rhs.buffer; return *this; }
    String& operator+=(const char* cstr) { if (cstr) buffer += cstr; return *this; }
    String& operator+=(char c) { buffer += c; return *this; }
    String& operator+=(int num) { buffer += String(num).buffer; return *this; }
    String& operator+=(unsigned int num) { buffer += String(num).buffer; return *this; }
    String& operator+=(long num) { buffer += String(num).buffer; return *this; }
    String& operator+=(unsigned long num) { buffer += String(num).buffer; return *this; }
    String& operator+=(float num) { buffer += String(num).buffer; return *this; }
    String& operator+=(double num) { buffer += String(num).buffer; return *this; }

    // Friend concatenation operators
    friend String operator+(const String& lhs, const String& rhs) {
        return String(lhs.buffer + rhs.buffer);
    }
    friend String operator+(const String& lhs, const char* rhs) {
        return String(lhs.buffer + (rhs ? rhs : ""));
    }
    friend String operator+(const char* lhs, const String& rhs) {
        return String((lhs ? lhs : "") + rhs.buffer);
    }

    // Comparison operators
    bool operator==(const String& rhs) const { return buffer == rhs.buffer; }
    bool operator==(const char* rhs) const { return buffer == (rhs ? rhs : ""); }
    bool operator!=(const String& rhs) const { return buffer != rhs.buffer; }
    bool operator!=(const char* rhs) const { return buffer != (rhs ? rhs : ""); }
    bool operator<(const String& rhs) const { return buffer < rhs.buffer; }
    bool operator>(const String& rhs) const { return buffer > rhs.buffer; }
    bool operator<=(const String& rhs) const { return buffer <= rhs.buffer; }
    bool operator>=(const String& rhs) const { return buffer >= rhs.buffer; }

    // Character access
    char charAt(unsigned int index) const {
        return index < buffer.length() ? buffer[index] : 0;
    }
    void setCharAt(unsigned int index, char c) {
        if (index < buffer.length()) buffer[index] = c;
    }
    char operator[](unsigned int index) const { return charAt(index); }
    char& operator[](unsigned int index) { return buffer[index]; }

    // String properties
    unsigned int length() const { return buffer.length(); }
    bool isEmpty() const { return buffer.empty(); }
    const char* c_str() const { return buffer.c_str(); }
    const std::string& str() const { return buffer; }

    // Search methods
    int indexOf(char ch, unsigned int fromIndex = 0) const {
        size_t pos = buffer.find(ch, fromIndex);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    int indexOf(const String& str, unsigned int fromIndex = 0) const {
        size_t pos = buffer.find(str.buffer, fromIndex);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    int indexOf(const char* str, unsigned int fromIndex = 0) const {
        if (!str) return -1;
        size_t pos = buffer.find(str, fromIndex);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    int lastIndexOf(char ch) const {
        size_t pos = buffer.rfind(ch);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    int lastIndexOf(char ch, unsigned int fromIndex) const {
        size_t pos = buffer.rfind(ch, fromIndex);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    int lastIndexOf(const String& str) const {
        size_t pos = buffer.rfind(str.buffer);
        return pos == std::string::npos ? -1 : (int)pos;
    }

    // Substring
    String substring(unsigned int beginIndex) const {
        if (beginIndex >= buffer.length()) return String();
        return String(buffer.substr(beginIndex));
    }
    String substring(unsigned int beginIndex, unsigned int endIndex) const {
        if (beginIndex >= buffer.length()) return String();
        if (endIndex > buffer.length()) endIndex = buffer.length();
        if (beginIndex >= endIndex) return String();
        return String(buffer.substr(beginIndex, endIndex - beginIndex));
    }

    // Modification methods
    void trim() {
        size_t start = buffer.find_first_not_of(" \t\n\r\f\v");
        if (start == std::string::npos) { buffer.clear(); return; }
        size_t end = buffer.find_last_not_of(" \t\n\r\f\v");
        buffer = buffer.substr(start, end - start + 1);
    }
    void toLowerCase() {
        std::transform(buffer.begin(), buffer.end(), buffer.begin(), ::tolower);
    }
    void toUpperCase() {
        std::transform(buffer.begin(), buffer.end(), buffer.begin(), ::toupper);
    }
    void replace(const String& find, const String& replaceStr) {
        size_t pos = 0;
        while ((pos = buffer.find(find.buffer, pos)) != std::string::npos) {
            buffer.replace(pos, find.buffer.length(), replaceStr.buffer);
            pos += replaceStr.buffer.length();
        }
    }
    void replace(char find, char replaceChar) {
        std::replace(buffer.begin(), buffer.end(), find, replaceChar);
    }
    void remove(unsigned int index) {
        if (index < buffer.length()) buffer.erase(index);
    }
    void remove(unsigned int index, unsigned int count) {
        if (index < buffer.length()) buffer.erase(index, count);
    }

    // Prefix/suffix checks
    bool startsWith(const String& prefix) const {
        return buffer.length() >= prefix.buffer.length() &&
               buffer.compare(0, prefix.buffer.length(), prefix.buffer) == 0;
    }
    bool startsWith(const char* prefix) const {
        if (!prefix) return false;
        size_t len = strlen(prefix);
        return buffer.length() >= len && buffer.compare(0, len, prefix) == 0;
    }
    bool endsWith(const String& suffix) const {
        return buffer.length() >= suffix.buffer.length() &&
               buffer.compare(buffer.length() - suffix.buffer.length(),
                            suffix.buffer.length(), suffix.buffer) == 0;
    }
    bool endsWith(const char* suffix) const {
        if (!suffix) return false;
        size_t len = strlen(suffix);
        return buffer.length() >= len &&
               buffer.compare(buffer.length() - len, len, suffix) == 0;
    }

    // Comparison methods
    bool equals(const String& s) const { return buffer == s.buffer; }
    bool equals(const char* cstr) const { return buffer == (cstr ? cstr : ""); }
    bool equalsIgnoreCase(const String& s) const {
        if (buffer.length() != s.buffer.length()) return false;
        for (size_t i = 0; i < buffer.length(); i++) {
            if (tolower(buffer[i]) != tolower(s.buffer[i])) return false;
        }
        return true;
    }
    int compareTo(const String& s) const { return buffer.compare(s.buffer); }

    // Conversion to numbers
    long toInt() const { return atol(buffer.c_str()); }
    float toFloat() const { return atof(buffer.c_str()); }
    double toDouble() const { return atof(buffer.c_str()); }

    // Memory management
    bool reserve(unsigned int size) { buffer.reserve(size); return true; }
    void clear() { buffer.clear(); }

    // Get bytes
    void getBytes(unsigned char* buf, unsigned int bufsize, unsigned int index = 0) const {
        if (!buf || bufsize == 0) return;
        unsigned int len = buffer.length();
        if (index >= len) { buf[0] = 0; return; }
        unsigned int copyLen = std::min(bufsize - 1, len - index);
        memcpy(buf, buffer.c_str() + index, copyLen);
        buf[copyLen] = 0;
    }
    void toCharArray(char* buf, unsigned int bufsize, unsigned int index = 0) const {
        getBytes((unsigned char*)buf, bufsize, index);
    }

    // Concatenation methods (Arduino compatibility - return bool)
    bool concat(const String& str) { buffer += str.buffer; return true; }
    bool concat(const char* cstr) { if (cstr) buffer += cstr; return true; }
    bool concat(char c) { buffer += c; return true; }
    bool concat(int num) { buffer += String(num).buffer; return true; }
    bool concat(unsigned int num) { buffer += String(num).buffer; return true; }
    bool concat(long num) { buffer += String(num).buffer; return true; }
    bool concat(unsigned long num) { buffer += String(num).buffer; return true; }
    bool concat(float num) { buffer += String(num).buffer; return true; }
    bool concat(double num) { buffer += String(num).buffer; return true; }

    // Explicit boolean conversion
    explicit operator bool() const { return !buffer.empty(); }

    // ArduinoJson Stream compatibility
    int read() {
        if (readPos >= buffer.length()) return -1;
        return (unsigned char)buffer[readPos++];
    }
    size_t write(uint8_t c) { buffer += (char)c; return 1; }
    size_t write(const uint8_t* s, size_t n) { buffer.append((const char*)s, n); return n; }
    int available() const { return buffer.length() - readPos; }
    void resetRead() { readPos = 0; }
};

// ============================================================================
// NUMERIC BASE CONSTANTS (for String constructor)
// ============================================================================

#ifndef DEC
#define DEC 10
#endif

#ifndef HEX
#define HEX 16
#endif

#ifndef OCT
#define OCT 8
#endif

#ifndef BIN
#define BIN 2
#endif

#endif // !ARDUINO (String class and numeric constants)

// ============================================================================
// STRING HELPER NAMESPACE (for std::string utilities)
// ============================================================================

namespace StringHelper {

// ============================================================================
// STRING COMPARISON / SEARCH
// ============================================================================

/**
 * @brief Check if string starts with prefix
 * @param str String to check
 * @param prefix Prefix to look for
 * @return true if str starts with prefix
 */
inline bool startsWith(const std::string& str, const std::string& prefix) {
    if (prefix.size() > str.size()) return false;
    return str.compare(0, prefix.size(), prefix) == 0;
}

/**
 * @brief Check if string starts with character
 * @param str String to check
 * @param c Character to look for
 * @return true if str starts with c
 */
inline bool startsWith(const std::string& str, char c) {
    return !str.empty() && str[0] == c;
}

/**
 * @brief Check if string ends with suffix
 * @param str String to check
 * @param suffix Suffix to look for
 * @return true if str ends with suffix
 */
inline bool endsWith(const std::string& str, const std::string& suffix) {
    if (suffix.size() > str.size()) return false;
    return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

/**
 * @brief Check if string ends with character
 * @param str String to check
 * @param c Character to look for
 * @return true if str ends with c
 */
inline bool endsWith(const std::string& str, char c) {
    return !str.empty() && str.back() == c;
}

/**
 * @brief Find index of character in string (Arduino-style: returns -1 if not found)
 * @param str String to search
 * @param c Character to find
 * @param from Starting position (default 0)
 * @return Index of character, or -1 if not found
 */
inline int indexOf(const std::string& str, char c, size_t from = 0) {
    size_t pos = str.find(c, from);
    return (pos == std::string::npos) ? -1 : static_cast<int>(pos);
}

/**
 * @brief Find index of substring in string (Arduino-style: returns -1 if not found)
 * @param str String to search
 * @param substr Substring to find
 * @param from Starting position (default 0)
 * @return Index of substring, or -1 if not found
 */
inline int indexOf(const std::string& str, const std::string& substr, size_t from = 0) {
    size_t pos = str.find(substr, from);
    return (pos == std::string::npos) ? -1 : static_cast<int>(pos);
}

/**
 * @brief Find last index of character in string
 * @param str String to search
 * @param c Character to find
 * @return Last index of character, or -1 if not found
 */
inline int lastIndexOf(const std::string& str, char c) {
    size_t pos = str.rfind(c);
    return (pos == std::string::npos) ? -1 : static_cast<int>(pos);
}

/**
 * @brief Find last index of substring in string
 * @param str String to search
 * @param substr Substring to find
 * @return Last index of substring, or -1 if not found
 */
inline int lastIndexOf(const std::string& str, const std::string& substr) {
    size_t pos = str.rfind(substr);
    return (pos == std::string::npos) ? -1 : static_cast<int>(pos);
}

// ============================================================================
// STRING MANIPULATION
// ============================================================================

/**
 * @brief Trim whitespace from both ends of string
 * @param str String to trim
 * @return Trimmed string
 */
inline std::string trim(const std::string& str) {
    auto start = std::find_if_not(str.begin(), str.end(),
        [](unsigned char c) { return std::isspace(c); });
    auto end = std::find_if_not(str.rbegin(), str.rend(),
        [](unsigned char c) { return std::isspace(c); }).base();
    return (start < end) ? std::string(start, end) : std::string();
}

/**
 * @brief Trim whitespace from both ends (in-place)
 * @param str String to trim (modified in place)
 */
inline void trimInPlace(std::string& str) {
    str = trim(str);
}

/**
 * @brief Convert string to lowercase
 * @param str String to convert
 * @return Lowercase string
 */
inline std::string toLowerCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::tolower(c); });
    return result;
}

/**
 * @brief Convert string to uppercase
 * @param str String to convert
 * @return Uppercase string
 */
inline std::string toUpperCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::toupper(c); });
    return result;
}

/**
 * @brief Get substring (Arduino-style with start and end index)
 * @param str Source string
 * @param beginIndex Start index (inclusive)
 * @param endIndex End index (exclusive, default to end of string)
 * @return Substring
 * @note Arduino substring(begin, end) is different from std::string::substr(pos, len)
 */
inline std::string substring(const std::string& str, size_t beginIndex, size_t endIndex = std::string::npos) {
    if (beginIndex >= str.size()) return "";
    if (endIndex == std::string::npos || endIndex > str.size()) {
        endIndex = str.size();
    }
    if (endIndex <= beginIndex) return "";
    return str.substr(beginIndex, endIndex - beginIndex);
}

/**
 * @brief Replace all occurrences of a substring
 * @param str Source string
 * @param from Substring to replace
 * @param to Replacement string
 * @return String with replacements
 */
inline std::string replace(const std::string& str, const std::string& from, const std::string& to) {
    if (from.empty()) return str;
    std::string result = str;
    size_t pos = 0;
    while ((pos = result.find(from, pos)) != std::string::npos) {
        result.replace(pos, from.length(), to);
        pos += to.length();
    }
    return result;
}

/**
 * @brief Remove a character from string
 * @param str Source string
 * @param c Character to remove
 * @return String with character removed
 */
inline std::string remove(const std::string& str, char c) {
    std::string result;
    result.reserve(str.size());
    for (char ch : str) {
        if (ch != c) result += ch;
    }
    return result;
}

// ============================================================================
// STRING CONVERSION
// ============================================================================

/**
 * @brief Convert string to integer
 * @param str String to convert
 * @return Integer value, or 0 if conversion fails
 */
inline int toInt(const std::string& str) {
    if (str.empty()) return 0;
    return std::atoi(str.c_str());
}

/**
 * @brief Convert string to long
 * @param str String to convert
 * @return Long value, or 0 if conversion fails
 */
inline long toLong(const std::string& str) {
    if (str.empty()) return 0;
    return std::atol(str.c_str());
}

/**
 * @brief Convert string to float
 * @param str String to convert
 * @return Float value, or 0.0 if conversion fails
 */
inline float toFloat(const std::string& str) {
    if (str.empty()) return 0.0f;
    return static_cast<float>(std::atof(str.c_str()));
}

/**
 * @brief Convert string to double
 * @param str String to convert
 * @return Double value, or 0.0 if conversion fails
 */
inline double toDouble(const std::string& str) {
    if (str.empty()) return 0.0;
    return std::atof(str.c_str());
}

/**
 * @brief Convert integer to string
 * @param value Integer value
 * @return String representation
 */
inline std::string fromInt(int value) {
    return std::to_string(value);
}

/**
 * @brief Convert float to string with specified precision
 * @param value Float value
 * @param precision Decimal places (default 2)
 * @return String representation
 */
inline std::string fromFloat(float value, int precision = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

/**
 * @brief Convert float to string with specified precision
 * @param value Double value
 * @param precision Decimal places (default 2)
 * @return String representation
 */
inline std::string fromDouble(double value, int precision = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

// ============================================================================
// STRING CHECKING
// ============================================================================

/**
 * @brief Check if string is empty (Arduino isEmpty())
 * @param str String to check
 * @return true if string is empty
 */
inline bool isEmpty(const std::string& str) {
    return str.empty();
}

/**
 * @brief Check if string equals another (case-sensitive)
 * @param str1 First string
 * @param str2 Second string
 * @return true if strings are equal
 */
inline bool equals(const std::string& str1, const std::string& str2) {
    return str1 == str2;
}

/**
 * @brief Check if string equals another (case-insensitive)
 * @param str1 First string
 * @param str2 Second string
 * @return true if strings are equal (ignoring case)
 */
inline bool equalsIgnoreCase(const std::string& str1, const std::string& str2) {
    if (str1.size() != str2.size()) return false;
    return std::equal(str1.begin(), str1.end(), str2.begin(),
        [](unsigned char a, unsigned char b) {
            return std::tolower(a) == std::tolower(b);
        });
}

/**
 * @brief Get character at index (with bounds checking)
 * @param str Source string
 * @param index Character index
 * @return Character at index, or '\0' if out of bounds
 */
inline char charAt(const std::string& str, size_t index) {
    return (index < str.size()) ? str[index] : '\0';
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Split string by delimiter
 * @param str String to split
 * @param delimiter Delimiter character
 * @return Vector of substrings
 */
inline std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(str);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

/**
 * @brief Join strings with delimiter
 * @param parts Vector of strings to join
 * @param delimiter Delimiter to insert between parts
 * @return Joined string
 */
inline std::string join(const std::vector<std::string>& parts, const std::string& delimiter) {
    std::string result;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) result += delimiter;
        result += parts[i];
    }
    return result;
}

/**
 * @brief Format string (printf-style) - returns std::string
 * @param format Format string
 * @param ... Arguments
 * @return Formatted string
 */
template<typename... Args>
inline std::string format(const char* fmt, Args... args) {
    int size = std::snprintf(nullptr, 0, fmt, args...);
    if (size <= 0) return "";
    std::string result(size + 1, '\0');
    std::snprintf(&result[0], size + 1, fmt, args...);
    result.resize(size);  // Remove null terminator from string
    return result;
}

} // namespace StringHelper

#endif // STRING_COMPAT_H
