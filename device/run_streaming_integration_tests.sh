#!/bin/bash

# Script to run streaming integration tests

echo "=================================="
echo "Running Streaming Integration Tests"
echo "=================================="

# Colors for output
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Run native integration tests
echo -e "\n${YELLOW}Running native streaming integration tests...${NC}"
pio test -e test_streaming_manager_integration
NATIVE_RESULT=$?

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

# Check if hardware is connected for embedded tests
if [ -n "$detected_port" ]; then
    echo -e "\n${YELLOW}Running embedded streaming performance tests...${NC}"
    echo "This will test long duration recording and performance metrics."
    echo "Tests will take approximately 2-3 minutes to complete."
    pio test -e test_streaming_performance
    EMBEDDED_RESULT=$?
else
    echo -e "\n${YELLOW}Skipping embedded tests - no device connected${NC}"
    echo "Connect device or set DEVICE_PORT=/dev/your-port to run performance tests"
    EMBEDDED_RESULT=0
fi

# Summary
echo -e "\n=================================="
echo "Test Summary"
echo "=================================="

if [ $NATIVE_RESULT -eq 0 ]; then
    echo -e "${GREEN}✓ Native integration tests passed${NC}"
else
    echo -e "${RED}✗ Native integration tests failed${NC}"
fi

if [ -n "$detected_port" ]; then
    if [ $EMBEDDED_RESULT -eq 0 ]; then
        echo -e "${GREEN}✓ Embedded performance tests passed${NC}"
    else
        echo -e "${RED}✗ Embedded performance tests failed${NC}"
    fi
fi

# Exit with error if any tests failed
if [ $NATIVE_RESULT -ne 0 ] || [ $EMBEDDED_RESULT -ne 0 ]; then
    exit 1
fi

echo -e "\n${GREEN}All streaming integration tests passed!${NC}"
exit 0