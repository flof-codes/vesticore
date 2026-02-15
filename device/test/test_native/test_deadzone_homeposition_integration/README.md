# DeadZone HomePosition Integration Test

## Purpose

This test suite verifies the integration between the DeadZone auto-adjustment system and the HomePositionManager variance tracking. It specifically tests for and prevents the regression where auto deadzone gets stuck at the minimum value (0.1°) due to inactive exercise state.

## Root Cause Analysis

The original bug occurred because:

1. **Auto deadzone was enabled** via `set dead_zone auto`
2. **Exercise was not properly started** - HomePositionManager never called `startExercise()` 
3. **No variance accumulation** - `updateEMA()` returns early when exercise is inactive
4. **Zero variance = zero RMS** - leads to minimum deadzone calculation
5. **Deadzone stuck at 0.1°** - due to `MIN_DEADZONE` constraint

## Test Coverage

### Core Bug Reproduction
- `test_deadzone_auto_adjustment_requires_active_exercise()` - Reproduces the exact bug scenario

### Correct Behavior Verification
- `test_deadzone_auto_adjustment_works_with_active_exercise()` - Shows working auto-adjustment
- `test_home_offset_application_without_exercise()` - Verifies offset calculation works independently
- `test_exercise_lifecycle_integration()` - Tests start/stop exercise effects

### Edge Cases
- `test_deadzone_static_mode_behavior()` - Static mode should ignore variance
- `test_deadzone_minimum_constraint()` - Minimum constraint behavior

## Data Flow Tested

```
Raw Sensor Data (25°, 8°, 2°)
    ↓
HomePositionManager.applyHomeOffset() → (5°, 3°, 2°) [with home at 20°, 5°, 0°]
    ↓
HomePositionManager.updateEMA() → Accumulates variance (only if exercise active)
    ↓
HomePositionManager.getVariances() → Returns variance values
    ↓
sqrt(variance) → RMS values
    ↓
DeadZone.updateFromRMS() → Auto-adjusts deadzone (only if auto enabled)
```

## Running the Test

```bash
# Run just this integration test
pio test -e test_native -f test_native/test_deadzone_homeposition_integration

# Run all native tests
pio test -e test_native
```

## Integration with CI/CD

This test should be run automatically as part of the test suite to prevent regression of the deadzone auto-adjustment issue.

## Key Insights

1. **Exercise lifecycle is critical** - HomePositionManager must be started for variance tracking
2. **Home offset works independently** - applyHomeOffset() works regardless of exercise state  
3. **Auto deadzone requires variance data** - zero variance always leads to minimum deadzone
4. **Static vs adaptive strategies behave differently** - static strategy ignores variance completely

This test ensures that future changes to exercise command implementations properly integrate with the HomePositionManager lifecycle.