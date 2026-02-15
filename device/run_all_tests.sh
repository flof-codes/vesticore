#!/bin/bash

# VestiCore Test Runner
# Runs all tests in the proper environments

echo "🧪 Running VestiCore Test Suite"
echo "================================"

# Track test results
native_failed=0
embedded_failed=0
device_connected=true

echo ""
echo "📱 Running Native Tests (cross-platform components)..."
echo "---------------------------------------------"

# List of native test directories (all currently working tests)
native_tests=(
    "test_audio_generator"
    "test_command_manager"
    "test_commands"
    "test_data_tracker"
    "test_deadzone_homeposition_integration"
    "test_downsampling_math"
    "test_downsampling_service"
    "test_home_position_manager"
    "test_json_exercise_config"
    "test_multi_imu"
    "test_orientation_estimator"
    "test_orientation_rate_config"
)

for test_name in "${native_tests[@]}"; do
    echo "Running $test_name..."
    if pio test -e test_native -f "test_native/$test_name" --without-uploading > /tmp/native_$test_name.log 2>&1; then
        echo "  ✅ $test_name PASSED"
    else
        echo "  ❌ $test_name FAILED (check: cat /tmp/native_$test_name.log)"
        ((native_failed++))
    fi
done

echo ""
echo "🔌 Running Embedded Tests (hardware integration)..."
echo "-------------------------------------------"

# Auto-detect device port, or use DEVICE_PORT env var if set
if [ -n "$DEVICE_PORT" ]; then
    detected_port="$DEVICE_PORT"
elif [ -e "/dev/cu.usbmodem101" ]; then
    detected_port="/dev/cu.usbmodem101"
elif ls /dev/cu.usbmodem* 1>/dev/null 2>&1; then
    detected_port=$(ls /dev/cu.usbmodem* | head -1)
elif ls /dev/ttyACM* 1>/dev/null 2>&1; then
    detected_port=$(ls /dev/ttyACM* | head -1)
elif ls /dev/ttyUSB* 1>/dev/null 2>&1; then
    detected_port=$(ls /dev/ttyUSB* | head -1)
else
    detected_port=""
fi

if [ -n "$detected_port" ]; then
    echo "✅ ESP32 device detected at $detected_port"

    if pio test -e test_embedded -f "test_embedded_main" > /tmp/embedded_test.log 2>&1; then
        echo "  ✅ test_embedded_main PASSED"
        # Extract test count from log
        test_count=$(grep "test cases:" /tmp/embedded_test.log | tail -1 | grep -o '[0-9]\+ succeeded' | grep -o '[0-9]\+' || echo "0")
        echo "  📊 $test_count individual embedded tests passed"
    else
        echo "  ❌ test_embedded_main FAILED (check: cat /tmp/embedded_test.log)"
        ((embedded_failed++))
    fi
else
    echo "⚠️  ESP32 device not found"
    echo "   Embedded tests skipped - connect device or set DEVICE_PORT=/dev/your-port"
    device_connected=false
fi

echo ""
echo "✅ Test Suite Complete!"
echo "======================="

total_errors=$((native_failed + embedded_failed))

if [ $native_failed -eq 0 ]; then
    echo "📱 Native tests: ✅ ALL PASSED"
else
    echo "📱 Native tests: ❌ $native_failed FAILED"
fi

if [ "$device_connected" = true ]; then
    if [ $embedded_failed -eq 0 ]; then
        echo "🔌 Embedded tests: ✅ ALL PASSED"
    else
        echo "🔌 Embedded tests: ❌ $embedded_failed FAILED"
    fi
else
    echo "🔌 Embedded tests: ⚠️  SKIPPED (no device)"
fi

if [ $total_errors -gt 0 ]; then
    echo ""
    echo "❌ $total_errors test(s) failed"
    echo ""
    echo "To debug failures:"
    echo "  cat /tmp/native_testname.log    # Check native test logs"
    echo "  cat /tmp/embedded_test.log      # Check embedded test log"
    exit 1
else
    echo ""
    echo "🎉 All available tests passed!"
fi

echo ""
echo "Manual test commands:"
echo "  pio test -e test_native                      # All native tests"
echo "  pio test -e test_embedded                    # All embedded tests"
echo "  pio test -e test_native -f test_native/test_command_manager  # Specific test"