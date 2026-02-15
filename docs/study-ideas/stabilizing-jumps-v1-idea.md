# Stabilizing Jumps Study - Idea (v1)

> **Status**: Study idea archive (not validated for execution)
> Document Version: 1.0.0
> Last Updated: 2025-01-13
> Study Type: Balance Recovery Assessment
> Protocol Status: Idea Only
> Privacy Note: Participant identifiers in this document are anonymized placeholder codes only (e.g., `P001`).

## 1. Executive Summary

### 1.1 Study Objectives

The Stabilizing Jumps Study investigates balance recovery performance following single-leg jumps across different surface conditions with and without real-time adaptive feedback. The primary research question examines whether real-time multimodal feedback improves stabilization performance after landing from a jump.

### 1.2 Key Measurements

- **Primary Outcome**: Standard deviation of head orientation during 5-second post-landing stabilization period
- **Secondary Outcomes**:
  - Time-windowed variance progression
  - Improvement percentage between feedback conditions
  - Surface-specific stabilization patterns
  - Jump-to-jump consistency within conditions

### 1.3 Protocol Overview

Participants perform 4 single-leg jumps per condition block, alternating legs with each jump. The study employs a 4×2 within-subjects factorial design (Surface × Feedback) with fixed eyes-open conditions. Each jump consists of a preparation/jump phase followed by a 5-second stabilization measurement period.

## 2. Device Configuration

### 2.1 Hardware Setup

#### 2.1.1 Sensor Configuration

- **IMU Type**: Dual LSM6DSV16X sensors
- **Mounting Position**: Ear level (bilateral placement)
- **Sampling Rate**: 3840Hz native, 4kHz sensor fusion
- **Data Output Rate**: 100Hz downsampled for recording
- **Microcontroller**: ESP32-S3 with dual-core architecture
- **Form Factor**: Head-mounted lightweight headset

#### 2.1.2 Feedback Systems

- **Audio Feedback**: Spatial audio via bone conduction or earphones
- **Audio Latency**: <10ms from orientation change to audio output
- **Metronome System**: Phase-based timing cues at configurable frequencies
- **Vibrotactile**: Optional tactile feedback (not used in this protocol)

### 2.2 Software Architecture

#### 2.2.1 Data Streaming

- **Protocol**: Binary streaming over Bluetooth Low Energy (BLE)
- **Service UUID**: `12345678-1234-5678-1234-56789abcdef0`
- **Data Characteristics**:
  - Orientation data (16-byte packets)
  - Home position tracking (16-byte packets)
  - Deadzone adaptation (16-byte packets)
- **Streaming Mode**: Batch mode for post-exercise analysis

#### 2.2.2 Jump Detection System

- **Algorithm**: JumpLandingDetector with exponential moving average (EMA) filtering
- **State Machine**: WAITING → PUSH_OFF → AIRBORNE → LANDED
- **Update Rate**: 100Hz for state transition checks
- **EMA Time Constant**: ~20ms for acceleration filtering

#### 2.2.3 Adaptive Feedback System

- **Type**: Adaptive rectangular deadzone
- **Adaptation Algorithm**: Exponential moving average with configurable factor
- **Audio Mapping**: Linear mode with pitch-frequency and roll-balance mapping
- **Real-time Updates**: Continuous adaptation during stabilization phase

## 3. Study Design

### 3.1 Overview

- **Design Type**: Within-subjects repeated measures
- **Factorial Structure**: 4×2 (Surface × Feedback)
- **Randomization**: Surface order can be randomized or manually set
- **Blinding**: Not applicable (participants aware of surface and feedback)
- **Total Duration**: Approximately 60-75 minutes per participant (including 15-minute warmup)

### 3.2 Experimental Conditions

#### 3.2.1 Surface Conditions (4 levels - primary protocol)

1. **Hard Ground**: Firm, stable surface (e.g., laboratory floor)
2. **Foam Surface**: Airex Balance-Pad (6cm thickness)
3. **Tilted Left**: Hard surface tilted 10 degrees to the left
4. **Tilted Right**: Hard surface tilted 10 degrees to the right

_Note: Tilted forward/backward conditions excluded as they show similar stabilization patterns to flat ground (see Section 11 - Study Design Rationale)_

#### 3.2.2 Feedback Conditions (2 levels)

1. **With Feedback**: Real-time adaptive audio feedback during stabilization
2. **Without Feedback**: No audio feedback, tracking only

#### 3.2.3 Condition Matrix

| Block | Surface              | Feedback | Jumps  | Order       |
| ----- | -------------------- | -------- | ------ | ----------- |
| 1-4   | Hard/Foam/Tilted L/R | No       | 4 each | First half  |
| 5-8   | Hard/Foam/Tilted L/R | Yes      | 4 each | Second half |

_Note: Total of 8 blocks (4 surfaces × 2 feedback conditions). Surface order within feedback conditions follows configured randomization. L=Left, R=Right_

### 3.3 Timing and Sequencing

#### 3.3.1 Block Ordering Rules

1. **Primary Rule**: No-feedback blocks always precede feedback blocks
2. **Surface Order**: Configurable (randomized or manual selection)
3. **Eyes Condition**: Fixed to eyes-open only (no eyes-closed variant)

#### 3.3.2 Rest Periods

- **Between Blocks**: 60 seconds mandatory rest
- **Within Blocks**: No rest between individual jumps
- **Skip Option**: Participants may skip rest if ready (minimum 30 seconds enforced)

## 4. Exercise Protocol

### 4.1 Jump Sequence Structure

#### 4.1.1 Phase 1 - Preparation/Jump Phase

- **Maximum Duration**: 20 seconds
- **Metronome Cue**: Single tone at 300ms (440Hz, A4 note)
- **Instructions**: "Jump when ready after the tone, arms free"
- **Arm Position**: Hands free for natural balance (higher real-world correlation)
- **Leg Alternation**: Right → Left → Right → Left (or participant preference)
- **Phase Termination**: Automatic on landing detection
- **Data Collection**: Tracking mode only (no feedback)

#### 4.1.2 Phase 2 - Stabilization Phase

- **Fixed Duration**: 5000ms (5 seconds)
- **Metronome Cue**: Single tone at 100ms (200Hz)
- **Task**: "Maintain balance on landing leg, arms free"
- **Arm Position**: Hands free for natural stabilization
- **Feedback Mode**:
  - With Feedback: Adaptive audio guidance
  - Without Feedback: Silent tracking
- **Data Collection**: Full orientation, home position, and deadzone tracking

### 4.2 Jump Detection Parameters

#### 4.2.1 Detection Thresholds

```
Push-off Detection:    1.9g (acceleration magnitude)
Airborne Detection:    0.7g (reduced gravity in flight)
Landing Detection:     1.5g (impact force threshold)
```

#### 4.2.2 Timing Constraints

```
Minimum Push-off Duration:  50ms (prevents false triggers)
Minimum Flight Time:        300ms (realistic jump duration)
Maximum Flight Time:        1200ms (safety timeout)
Post-landing Settling:      100ms (prevents re-triggering)
```

### 4.3 Adaptive Feedback Configuration

#### 4.3.1 Deadzone Parameters

```
Initial Deadzone (Pitch):   4.0 degrees
Initial Deadzone (Roll):    4.0 degrees
Adaptation Factor:          0.8
Initial Time Constant:      0.01 seconds (fast initial response)
Target Time Constant:       0.5 seconds (stable adaptation)
Warmup Duration:           2000ms (2 seconds)
```

#### 4.3.2 Audio Feedback Settings

```
Audio Mode:                Linear mapping
Sensitivity Multiplier:    1.5
Frequency Range:           200-800Hz (pitch axis)
Balance Mapping:           Left-Right stereo (roll axis)
Deadzone Behavior:         Silent within deadzone
```

## 5. Data Collection

### 5.1 Primary Measurements

#### 5.1.1 Orientation Data

- **Sampling Rate**: 100Hz (downsampled from 4kHz)
- **Components**: Pitch, Roll, Yaw (degrees)
- **Reference Frame**: Head-fixed coordinate system
- **Timestamp Resolution**: Millisecond precision

#### 5.1.2 Home Position Tracking

- **Update Rate**: 10Hz during stabilization
- **Algorithm**: EMA-based dynamic tracking
- **Time Constant**: 30 seconds (gradual adaptation)
- **Manual Reset**: Set at study beginning

#### 5.1.3 Deadzone Adaptation (Feedback Conditions Only)

- **Update Rate**: 10Hz
- **Components**: Pitch threshold, Roll threshold
- **Storage**: Time-series for adaptation analysis

### 5.2 Derived Metrics

#### 5.2.1 Stabilization Metrics (Roll-Focused Analysis)

- **Roll Standard Deviation**: Primary metric calculated over 5-second window
- **Pitch Standard Deviation**: Secondary metric (minimal variation expected)
- **Combined Stability Score**: √(SD²_pitch + SD²_roll) with roll dominance
- **Time to Roll Stability**: Time to reach <2° standard deviation in roll axis
- **Peak Roll Deviation**: Maximum lateral displacement during stabilization

_Note: Analysis focuses on roll axis as single-leg jumps primarily challenge medial-lateral balance_

#### 5.2.2 Comparative Metrics

- **Improvement Percentage**: ((No_Feedback - With_Feedback) / No_Feedback) × 100%
- **Surface Effect**: Difference between surfaces (hard, foam, tilted conditions)
- **Jump Consistency**: Within-condition variance across 4 jumps
- **Learning Effect**: Trend analysis across sequential jumps

## 6. Study Execution Flow

### 6.1 Warmup Protocol

#### 6.1.1 Device Familiarization (3 minutes)

1. **Initial Orientation**: Participant wears VestiCore headset
2. **Feedback Introduction**: 3-minute familiarization with device feedback
   - Real-time audio feedback demonstration
   - Live visual feedback on screen for understanding
   - Practice head movements to experience feedback modalities
3. **Comfort Adjustment**: Ensure proper headset fit and comfort

#### 6.1.2 Practice Jumps (3 minutes)

1. **Surface Familiarization**: Practice jumps on all 4 surfaces
   - 1-2 practice jumps per surface
   - Both with and without feedback conditions
   - Allows participants to feel safe on tilted surfaces
2. **Signal Recognition**: Learn device cues
   - Preparation tone (440Hz)
   - Stabilization tone (200Hz)
   - Feedback patterns during balance

#### 6.1.3 Instructions and Break (9 minutes)

1. **Protocol Explanation**: Detailed study instructions
2. **Questions and Clarification**: Address participant concerns
3. **10-Minute Break**: Mandatory rest before study begins
   - Total warmup duration: ~15 minutes including explanations

### 6.2 Setup Phase

#### 6.2.1 Participant Configuration

1. Enter anonymized participant code (e.g., `P001`)
2. Select surface conditions (Hard, Foam, Tilted Left, Tilted Right)
3. Configure surface order (random/manual)
4. Confirm 4 jumps per condition
5. Verify 60-second rest periods

#### 6.2.2 Device Preparation

1. Power on VestiCore headset
2. Establish BLE connection
3. Calibrate IMU sensors
4. Set initial home position
5. Verify audio feedback system

### 6.3 Execution Phase

#### 6.3.1 Pre-Block Procedures

1. Position participant on designated surface
2. Provide condition-specific instructions
3. Ensure proper single-leg stance readiness
4. Confirm leg alternation pattern

#### 6.3.2 Jump Execution Sequence

```
For each block (1-8):
  1. Display block information (surface, feedback status)
  2. Countdown (3 seconds)
  3. For each jump (1-4):
     a. Play preparation tone (440Hz)
     b. Monitor for jump detection
     c. On landing: Play stabilization tone (200Hz)
     d. Record 5 seconds of stabilization
     e. Prepare for next jump (alternate leg)
  4. If not final block: Enforce 60-second rest
```

#### 6.3.3 Progress Tracking

- Real-time progress bar showing current jump/block
- Estimated time remaining display
- Option to pause between jumps (emergency only)
- Cancellation with partial data save capability

### 6.4 Analysis Phase

#### 6.4.1 Automatic Processing

1. Extract stabilization segments from session data
2. Calculate per-jump standard deviations
3. Aggregate by condition (surface × feedback)
4. Generate comparative visualizations
5. Compute improvement metrics

#### 6.4.2 Data Visualization

- **Variance Charts**: Time-series of windowed variance
- **Box Plots**: Distribution by condition
- **Improvement Bars**: Percentage change with feedback
- **Data Tables**: Raw values with trial counts

#### 6.4.3 Export Capabilities

- PostgreSQL database upload
- CSV export for external analysis
- PDF report generation (optional)
- Raw session data backup

## 7. Data Analysis Methods

### 7.1 Stabilization Analysis

#### 7.1.1 Data Preprocessing

1. **Segment Extraction**: Isolate 5-second post-landing periods
2. **Outlier Detection**: Flag jumps with incomplete data
3. **Baseline Correction**: Reference to home position
4. **Filtering**: Optional low-pass filter (10Hz cutoff)

#### 7.1.2 Statistical Calculations

```python
For each jump:
  1. Extract orientation samples (500 samples @ 100Hz)
  2. Calculate standard deviation per axis
  3. Compute combined stability: √(σ²_pitch + σ²_roll)

For each condition:
  1. Average across 4 jumps
  2. Calculate 95% confidence intervals
  3. Perform within-subject comparisons
```

### 7.2 Visualization Components

#### 7.2.1 Primary Visualizations (Roll-Focused)

1. **Roll Stabilization Curves**: Mean ± SE over time by condition
2. **Roll Condition Comparison**: Bar charts with error bars for roll axis
3. **Individual Roll Progress**: Jump-by-jump performance in medial-lateral plane
4. **Surface × Feedback Interaction**: 4×2 interaction plot for roll stability

#### 7.2.2 Secondary Visualizations

1. **Deadzone Adaptation**: Threshold changes over time (feedback only)
2. **Learning Curves**: Performance across sequential jumps
3. **Distribution Plots**: Histogram/density of stability scores
4. **Correlation Matrix**: Relationships between metrics

## 8. Quality Control

### 8.1 Data Validation

#### 8.1.1 Jump Detection Verification

- Confirm 4 valid jumps per block
- Verify flight time within 300-1200ms range
- Check landing detection timing
- Flag anomalous acceleration patterns

#### 8.1.2 Data Completeness Checks

```
Required per jump:
- Preparation phase: Variable duration, max 20 seconds
- Stabilization phase: Exactly 500 samples (5 seconds @ 100Hz)
- Mode transitions: Clean 0→1 transition with jump_end_event
- Metadata integrity: Timestamps, mode indices, transition reasons
```

### 8.2 Error Handling

#### 8.2.1 Common Issues and Solutions

| Issue                    | Detection               | Resolution                      |
| ------------------------ | ----------------------- | ------------------------------- |
| Failed jump detection    | No mode transition      | Manual skip, mark as invalid    |
| Incomplete stabilization | <500 samples            | Exclude from analysis           |
| Device disconnection     | BLE connection lost     | Resume from last completed jump |
| Double jump              | Multiple detections <2s | Use first detection only        |

#### 8.2.2 Data Recovery Protocols

1. **Partial Session**: Save completed jumps, allow continuation
2. **Corrupted Data**: Flag and exclude, maintain trial count
3. **Sensor Drift**: Re-calibration between blocks if needed
4. **Missing Metadata**: Reconstruct from binary data if possible

## 10. Safety Considerations

### 10.1 Participant Safety

#### 10.1.1 Pre-Study Screening

- No recent lower extremity injuries (within 6 months)
- No vestibular or balance disorders
- Ability to perform single-leg jumps safely
- No cardiovascular contraindications to exercise

#### 10.1.2 Environmental Safety

- Clear jump area (2m radius minimum)
- Non-slip surface preparation
- Proper foam pad placement and stability
- Secure tilted surface setup (10 degree angle precisely)
- Emergency stop protocol established

### 10.2 Protocol Limits

#### 10.2.1 Maximum Exposure

- **Jumps per Block**: 4 (alternating legs)
- **Total Jumps**: 32 per participant (8 blocks × 4 jumps)
- **Practice Jumps**: ~8 during warmup (not recorded)
- **Rest Enforcement**: Minimum 60 seconds between blocks
- **Session Duration**: Maximum 75 minutes total (including warmup)

#### 10.2.2 Fatigue Management

- Monitor for signs of fatigue between blocks
- Allow extended rest if requested
- Option to split session across days if needed
- Discontinuation criteria clearly defined

### 10.3 Data Protection

- Anonymized participant IDs only
- Secure data transmission via encrypted BLE
- Local data backup before upload
- GDPR-compliant data handling procedures

## Appendix A: Leg Alternation Pattern

The standard alternation pattern for 4 jumps per block:

1. **Jump 1**: Preferred leg (usually right)
2. **Jump 2**: Non-preferred leg (usually left)
3. **Jump 3**: Preferred leg
4. **Jump 4**: Non-preferred leg

Participants may choose their starting leg based on comfort. The alternation pattern prevents fatigue accumulation in a single leg and provides balanced data collection.

## Appendix B: Surface Specifications

### Hard Ground

- Laboratory floor or similar firm surface
- Level and stable
- Non-slip but not excessively grippy
- Consistent across all participants

### Foam Surface

- Airex Balance-Pad (medium density)
- Thickness: 6cm
- Size: 50cm × 40cm
- Check for compression/wear between participants

### Tilted Surfaces (Primary Protocol: Left and Right Only)

- **Base**: Stable wooden or metal platform
- **Angle**: 10 degrees from horizontal (precise)
- **Directions Used**:
  - Left tilt (left side lower) - challenges medial-lateral balance
  - Right tilt (right side lower) - challenges medial-lateral balance
- **Directions Excluded** (see Section 11.2):
  - Forward tilt (similar to flat ground)
  - Backward tilt (similar to flat ground)
- **Surface**: Non-slip material on top
- **Size**: 50cm × 50cm
- **Verification**: Use digital inclinometer to confirm 10 degree angle

## Appendix C: Troubleshooting Guide

### Common Issues During Study

| Symptom               | Likely Cause          | Solution                                         |
| --------------------- | --------------------- | ------------------------------------------------ |
| No jump detection     | Threshold too high    | Verify participant jumping with sufficient force |
| Premature detection   | Threshold too low     | Check for pre-jump movements                     |
| Audio delay/glitches  | BLE interference      | Ensure clear BLE environment                     |
| Missing data          | Buffer overflow       | Reduce concurrent processes                      |
| Drift in orientation  | IMU calibration       | Re-calibrate between blocks                      |
| Tilted surface issues | Incorrect angle setup | Verify 10 degree angle with inclinometer         |

## 11. Study Design Rationale

### 11.1 Arm Position - Hands Free

**Decision**: Participants maintain arms free during both jump and stabilization phases.

**Rationale**:

- **Ecological Validity**: Natural arm movements reflect real-world balance recovery strategies
- **Higher Correlation**: Free arm movement correlates better with daily activities and fall prevention
- **Compensatory Strategies**: Allows observation of natural compensatory arm movements
- **Safety**: Participants can use arms for recovery if needed, reducing fall risk

**Alternative Considered**: Arms crossed (common in balance studies)

- Pros: Standardizes upper body contribution, isolates lower body balance
- Cons: Artificial constraint, reduces real-world applicability, increases fall risk

### 11.2 Surface Selection - Exclusion of Forward/Backward Tilt

**Decision**: Primary protocol uses 4 surfaces (Hard, Foam, Tilted Left, Tilted Right), excluding forward/backward tilts.

**Rationale**:

- **Biomechanical Similarity**: Forward/backward tilts produce similar ankle strategy responses to flat ground
- **Roll Axis Focus**: Single-leg jumps primarily challenge medial-lateral (roll) balance
- **Minimal Pitch Variation**: Pilot data shows minimal pitch axis variation during single-leg stabilization
- **Study Efficiency**: Reduces total jumps from 48 to 32, decreasing fatigue effects
- **Time Optimization**: Shortens protocol from 90 to 75 minutes

**Evidence**: Preliminary testing showed:

- Forward tilt: Similar stabilization pattern to hard ground (ankle dorsiflexion compensation)
- Backward tilt: Similar stabilization pattern to hard ground (ankle plantarflexion compensation)
- Lateral tilts: Distinct challenge requiring hip strategy and significant roll corrections

### 11.3 Analysis Focus - Roll Axis Priority

**Decision**: Primary analysis focuses on roll (medial-lateral) axis with pitch as secondary measure.

**Rationale**:

- **Task Specificity**: Single-leg stance inherently challenges medial-lateral balance
- **Greater Variance**: Roll axis shows larger standard deviations and clearer surface effects
- **Clinical Relevance**: Lateral instability is stronger predictor of fall risk
- **Feedback Effectiveness**: Audio feedback more effective for left-right balance corrections

**Supporting Data**: Expected variance ratios

- Roll SD: 3-6 degrees (high variance)
- Pitch SD: 1-2 degrees (low variance)
- Roll/Pitch ratio: ~3:1

### 11.4 Eyes Open Only Protocol

**Decision**: Study uses only eyes-open condition, excluding eyes-closed variant.

**Rationale**:

- **Safety Priority**: Single-leg jumps with eyes closed pose significant injury risk
- **Real-World Relevance**: Most daily activities and falls occur with eyes open
- **Ceiling Effect Avoidance**: Eyes-closed might exceed participants' balance capabilities
- **Focus on Feedback**: Primary research question concerns audio feedback effectiveness

### 11.5 Fixed Jump Count and Alternation

**Decision**: 4 jumps per block with strict leg alternation (R-L-R-L or L-R-L-R).

**Rationale**:

- **Fatigue Management**: Alternation prevents single-leg fatigue accumulation
- **Balanced Data**: Equal representation of both legs in analysis
- **Statistical Power**: 4 jumps provides sufficient within-condition variability assessment
- **Time Efficiency**: Balances data collection needs with participant endurance

### 11.6 Warmup Protocol Inclusion

**Decision**: Comprehensive 15-minute warmup with practice jumps on all surfaces.

**Rationale**:

- **Safety**: Familiarization reduces injury risk, especially on tilted surfaces
- **Anxiety Reduction**: Practice builds confidence before data collection
- **Signal Learning**: Participants learn metronome cues and feedback patterns
- **Performance Stability**: Reduces learning effects during actual data collection
- **Informed Consent**: Participants fully understand task demands before committing

## Document Revision History

- **Version 1.0.0** (2025-01-13): Initial protocol specification
- Study configuration: 4 jumps with leg alternation, 60-second rest periods
- Eyes-open only condition confirmed
- Primary protocol: 4 surface conditions (Hard, Foam, Tilted Left, Tilted Right)
- Roll-focused analysis based on single-leg jump biomechanics
- Comprehensive warmup protocol with safety considerations
