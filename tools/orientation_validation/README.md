# Orientation Validation Tool

Validates VestiCore's dual-IMU orientation accuracy against a BNO086 reference.

## Quick Start

```bash
# 1. Build and flash BNO086 reference device
cd tools/orientation_validation
pio run -t upload -t monitor

# 2. Build and flash VestiCore in debug mode (from device/ directory)
cd ../../device
pio run -e orientation_validation -t upload

# 3. Record data from both devices
cd ../tools/orientation_validation
pip install pyserial pandas numpy matplotlib  # First time only
python dual_serial_reader.py --vesticore /dev/ttyUSB0 --bno086 /dev/ttyUSB1

# 4. Analyze results
python analyze_orientation.py orientation_TIMESTAMP.csv --plot
```

## Hardware Setup

### BNO086 Reference Device (SPI Mode)

**Important**: Solder PS0 and PS1 jumpers on SparkFun BNO086 board for SPI mode.

| BNO086 Pin | ESP32-S3 Pin | Notes |
|------------|--------------|-------|
| VCC        | 3.3V         | |
| GND        | GND          | |
| SCK        | GPIO 9       | SPI clock |
| DI (MOSI)  | GPIO 7       | Data IN to BNO086 |
| DO (MISO)  | GPIO 8       | Data OUT from BNO086 |
| CS         | GPIO 44      | Chip select |
| INT        | GPIO 5       | **Required** for SPI |
| RST        | GPIO 4       | Reset |

### Physical Mounting

1. Mount BNO086 module rigidly to VestiCore headband
2. Ensure both devices experience identical motion
3. Align axes as closely as possible

## Data Format

### VestiCore Output (400 Hz) - orientation_validation build
```
V,pitch,roll,yaw    # Averaged (dual-IMU)
L,pitch,roll,yaw    # Left IMU only
R,pitch,roll,yaw    # Right IMU only
```

### BNO086 Output (400 Hz)
```
B,pitch,roll,yaw    # Game Rotation Vector (no magnetometer)
```

All angles in degrees with 2 decimal places.

## Test Protocol

### Full Validation Test (with calibration)

This protocol aligns coordinate frames between VestiCore and BNO086:

1. **Setup**: Mount both devices rigidly together
2. **Start recording**: `python dual_serial_reader.py -v PORT1 -b PORT2 -g`
3. **Flat calibration** (0-30s): Place flat on stable surface
4. **Change position** (30-40s): Tilt to ~30° angle
5. **Tilt calibration** (40-70s): Hold steady at ~30°
6. **Drop tests** (70s+): Perform drop tests (30° → 0°)
7. **Stop**: Ctrl+C to save

Use `-g` flag for guided mode with audio prompts at each phase transition.

**Analysis with calibration:**
```bash
python analyze_orientation.py validation.csv \
    --cal-flat-end 30 --cal-tilt-start 40 --cal-tilt-end 70 \
    --axis roll --plot
```

### Quick Static Noise Test (no calibration)
1. Place device flat on stable surface
2. Record 60 seconds: `python dual_serial_reader.py -v PORT1 -b PORT2 -o static_test.csv`
3. Analyze: `python analyze_orientation.py static_test.csv --static-end 60`

### Drop Test Protocol
1. Mount assembly on ~30° incline
2. Start recording
3. Hold steady for 2 seconds
4. Release quickly to flat (0°)
5. Wait 5 seconds (settling)
6. Repeat 5-10 times
7. Ctrl+C to stop and save

## Build Commands

### BNO086 Reference Device
```bash
cd tools/orientation_validation
pio run -t upload -t monitor
```

### VestiCore Debug Mode
```bash
cd device
pio run -e orientation_validation -t upload -t monitor
```

## Python Scripts

### dual_serial_reader.py
Records from both devices simultaneously with PC timestamps.

```bash
# List available ports
python dual_serial_reader.py --list

# Record from both devices
python dual_serial_reader.py -v /dev/ttyUSB0 -b /dev/ttyUSB1 -o test.csv

# VestiCore only (for testing)
python dual_serial_reader.py -v /dev/ttyUSB0 --vesticore-only
```

### analyze_orientation.py
Computes validation metrics from recorded data.

```bash
# Basic analysis
python analyze_orientation.py test.csv

# With plots
python analyze_orientation.py test.csv --plot

# Save plot to file
python analyze_orientation.py test.csv --save-plot results.png

# Specify analysis window
python analyze_orientation.py test.csv --static-start 5 --static-end 65
```

## Expected Results

### Static Noise (60s flat)
| Source | Typical Pitch SD | Typical Roll SD |
|--------|------------------|-----------------|
| V (dual-IMU) | ~0.01° | ~0.01° |
| L (left only) | ~0.015° | ~0.015° |
| R (right only) | ~0.015° | ~0.015° |
| B (BNO086) | ~0.02° | ~0.02° |

**Expected**: Dual-IMU reduces noise by ~30% vs single IMU.

### Drop Test (30° → 0°)
| Metric | Target |
|--------|--------|
| Overshoot | < 2° |
| Settling time | < 500ms |
| Final offset | < 0.5° |
| VestiCore vs BNO086 | Similar response |

## Troubleshooting

| Issue | Solution |
|-------|----------|
| No serial output | Check baud rate (921600) |
| "Port not found" | Run `python dual_serial_reader.py --list` |
| BNO086 not detected | Check: PS0/PS1 soldered? INT connected? SPI wiring correct? |
| LED blinking fast | BNO086 init failed - check wiring |
| Low sample rate | Ensure both devices on separate USB ports |
