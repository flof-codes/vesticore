# VestiCore Device Testing

This directory contains comprehensive tests for the ESP32-based VestiCore device firmware.

## Test Structure

### Native Tests (`test_native/`)
Unit tests that run on the development machine without hardware dependencies.

- **test_orientation_estimator/** - Tests for orientation estimation algorithms and axis mapping
- **test_command_manager/** - Tests for command execution patterns and state management  
- **test_audio_generator/** - Tests for audio mapping modes and feedback algorithms
- **test_data_tracker/** - Tests for data recording and streaming functionality

### Embedded Tests (`test_embedded/`)
Integration tests that run on actual ESP32 hardware.

- **test_imu_hardware/** - Hardware-in-the-loop tests for IMU sensors
- **test_ble_integration/** - BLE communication and protocol tests
- **test_timing_performance/** - Real-time performance and latency validation

### Mocks (`mocks/`)
Hardware abstraction mocks for native testing.

- **MockMultiIMU.h** - Simulated dual IMU sensor interface
- **MockBleService.h** - BLE communication simulation
- **MockAudioGenerator.h** - Audio processing simulation

## Running Tests

### Native Unit Tests
```bash
# Run all native tests
pio test -e test_native

# Run specific test
pio test -e test_native -f test_orientation_estimator

# Verbose output
pio test -e test_native -v
```

### Embedded Integration Tests  
```bash
# Run on connected ESP32 device
pio test -e test_embedded

# Upload and monitor specific test
pio test -e test_embedded -f test_imu_hardware
```

### All Tests
```bash
# Run both native and embedded tests
pio test
```

## Test Categories

### Functional Tests
- Component behavior validation
- Algorithm correctness verification  
- Configuration parsing and validation
- Command execution workflows

### Performance Tests
- 4kHz feedback loop timing verification
- Audio latency measurement (<10ms requirement)
- Memory usage profiling
- CPU load analysis under different conditions

### Integration Tests
- Hardware communication validation
- Multi-core task coordination
- Real-time constraint verification
- Power management behavior

### Robustness Tests  
- Error handling and recovery
- Boundary condition testing
- Resource exhaustion scenarios
- Invalid input handling

## Test Framework

**Unity Framework**: Lightweight unit testing framework designed for embedded systems
- Simple assertion macros (TEST_ASSERT_EQUAL, TEST_ASSERT_TRUE, etc.)
- Minimal memory footprint
- Cross-platform compatibility

**Mock Objects**: Custom hardware abstraction layer for testing without physical hardware
- Deterministic behavior for repeatable tests
- Configurable failure simulation
- State inspection capabilities

## Test Guidelines

### Writing New Tests

1. **Follow naming convention**: `test_component_functionality`
2. **Use descriptive assertions**: Include failure messages for debugging
3. **Test edge cases**: Boundary values, error conditions, resource limits
4. **Keep tests focused**: One concept per test function
5. **Clean up resources**: Use setUp/tearDown for initialization

### Test Data Management

- Use realistic test data that reflects actual usage
- Test with both normal and extreme values
- Include temperature compensation scenarios
- Validate multi-IMU sensor fusion accuracy

### Performance Testing

- Measure timing with hardware timers, not software delays
- Test under different CPU loads
- Validate real-time constraints (4kHz feedback loop)
- Monitor memory allocation patterns

## Continuous Integration

Tests are designed to run in automated CI/CD pipelines:

- **Native tests** run on build servers for fast feedback
- **Embedded tests** run on hardware-in-the-loop setups
- **Performance regression** detection through baseline comparisons
- **Code coverage** analysis for test completeness

## Expected Test Results

### Native Tests
- All algorithm tests should pass with floating-point precision
- Mock hardware simulations should provide deterministic results
- Command pattern tests verify state machine behavior

### Embedded Tests  
- IMU initialization success rate >95%
- Sampling rate achievement >3000Hz
- Audio latency <10ms consistently
- BLE communication reliability >99%

## Troubleshooting

### Common Issues

**Native Tests Fail**:
- Check Unity framework installation
- Verify mock implementations match real hardware interfaces
- Ensure floating-point precision settings are appropriate

**Embedded Tests Fail**:
- Verify hardware connections (I2C/SPI for IMUs)
- Check power supply stability
- Ensure firmware upload succeeded
- Monitor serial output for hardware error messages

**Performance Tests Fail**:
- Check system load during testing
- Verify timer configuration and accuracy
- Monitor for memory fragmentation
- Ensure adequate power supply for high-frequency operation

### Debug Tools

- Serial output monitoring: `pio device monitor -b 921600`
- Timing analysis: Use built-in `TimingTracker` class
- Memory profiling: ESP32 heap analysis tools
- Logic analyzer: For verification of I2S audio timing

## Adding New Tests

1. Create test file in appropriate directory (`test_native/` or `test_embedded/`)
2. Include Unity framework: `#include <unity.h>`
3. Implement setUp/tearDown functions
4. Write test functions with `test_` prefix
5. Add RUN_TEST calls in setup() function
6. Update this README with test description

For examples, see existing test files in each category.