# Multimodal Jump Study - Idea

> **Status**: Study idea archive (not validated for execution)
> Document Version: 1.0.0
> Last Updated: 2025-08-20
> Study Type: Multimodal Feedback Comparison for Balance Recovery
> Protocol Status: Idea Only
> Privacy Note: Participant identifiers in this document are anonymized placeholder codes only (e.g., `P001`).

## 1. Executive Summary

### 1.1 Study Objectives
The Multimodal Jump Study investigates the comparative effectiveness of auditory versus visual feedback modalities on balance recovery following single-leg jumps. The study employs a within-subject design to test the primary hypothesis that auditory feedback provides superior balance improvement compared to visual feedback due to lower cognitive load and faster processing pathways.

**H1: Auditory Superiority Hypothesis**
Auditory feedback will produce greater reduction in postural sway compared to visual feedback, with the effect most pronounced on compliant (foam) surfaces where proprioceptive information is degraded.

**H2: Modality-Specific Learning**
Retention effects will be modality-specific, with auditory feedback producing more robust motor learning due to its alignment with natural vestibular-auditory integration pathways.

### 1.2 Key Measurements
- **Primary Outcome**: Roll axis standard deviation during 0-8 second post-landing stabilization
- **Secondary Outcomes**:
  - Sliding window variance analysis (0.1-1.5s windows)
  - Between-modality comparison (auditory vs visual vs control)
  - Surface-specific effects (hard vs foam)
  - Retention assessment (optional phases 4-5)
  - Time to stabilization metrics

### 1.3 Protocol Overview
Participants perform configurable numbers of single-leg jumps (1-10 per block) across different feedback conditions. The study uses either 3 phases (Control → Modality A → Modality B) or 5 phases with retention testing. Feedback order can be counterbalanced (randomized or manual) to control for order effects. Each jump includes preparation, landing detection, and 8-second stabilization measurement.

## 2. Device Configuration

### 2.1 Hardware Setup

#### 2.1.1 Sensor Configuration
- **IMU Type**: Dual LSM6DSV16X sensors
- **Mounting Position**: Ear level (bilateral placement)
- **Sampling Rate**: 3840Hz native, 4kHz sensor fusion
- **Data Output Rate**: 100Hz for recording and live feedback
- **Microcontroller**: ESP32-S3 with dual-core architecture
- **Form Factor**: Head-mounted lightweight headset

#### 2.1.2 Feedback Systems

**Audio Feedback**:
- **Output**: Spatial audio via headphones/speakers
- **Latency**: End-to-end typically ~2–5ms (IMU 4kHz sampling + orientation estimation + mapping + 96kHz I2S output). Audio buffer component alone is ~1ms (32-sample buffers × 3 DMA at 96kHz). Under load, latency may approach but generally remains <10ms.
- **Mapping**: Linear mode (roll → stereo pan amplitude, pitch → base tone frequency)
- **Frequency Range**: ~150–1550Hz (base 150Hz + up to ~1400Hz with |pitch| after deadzone/sensitivity)
- **Deadzone**: Adaptive with 2s warmup (initial 4.0° pitch/roll, factor 0.8; smooth transition)

**Visual Feedback**:
- **Display**: External screen positioned ~2m at eye level
- **Update Rate**: UI refresh ~60Hz (data sampled at 100Hz)
- **Visualization**: Real-time scatter/trace with x=roll, y=pitch, gradient trail, and prominent current-position dot
- **Trail Effect**: ~1–3 seconds depending on view (≈1s in console widgets, ≈3s in fullscreen overlay)
- **Deadzone**: No muting in visual mode; optional deadzone overlay may be shown as guidance but is not enforced
- **Color Coding**: Gradient path (blue→cyan→yellow→orange→red by recency), current dot red with white outline

### 2.2 Software Architecture

#### 2.2.1 Data Streaming
- **Protocol**: Binary streaming over BLE
- **Service UUID**: `12345678-1234-5678-1234-56789abcdef0`
- **Streaming Modes**:
  - Control blocks: `batch` mode
  - Auditory blocks: `batch` mode
  - Visual blocks: `hybrid` mode (live + batch)
- **Data Characteristics**: Orientation, home position, deadzone

#### 2.2.2 Jump Detection System
- **Algorithm**: JumpLandingDetector with EMA filtering
- **State Machine**: WAITING → PUSH_OFF → AIRBORNE → LANDED
- **Thresholds**:
  - Push-off: 1.9g
  - Airborne: 0.7g
  - Landing: 1.5g
- **Timing Constraints**:
  - Min push-off: 50ms
  - Min flight: 300ms

#### 2.2.3 Feedback Configurations

**Auditory Feedback Mode**:
```
Audio Mode:              LINEAR
Sensitivity:             1.5
Initial Deadzone:        4.0° (pitch and roll)
Adaptation Factor:       0.8 (auto deadzone tightening)
Warmup Duration:         2000ms
Pitch→Frequency:         base ≈150Hz + |pitchNorm| × 1400Hz (clamped)
Roll→Stereo Pan:         amplitude pan proportional to rollNorm (after deadzone)
```

**Visual Feedback Mode**:
```
Streaming:              HYBRID (live + batch)
Update Rate:            ~60Hz UI (100Hz data sampling)
Deadzone:               Disabled (no muting; overlay optional)
Fullscreen Service:     Enabled for visual blocks
Visualization:          Real-time trace with gradient trail; current dot highlighted
```

## 3. Study Design

### 3.1 Overview
- **Design Type**: Within-subjects repeated measures
- **Factorial Structure**: 3×2 (Feedback × Surface)
- **Counterbalancing**: Randomized or manual feedback order
- **Blinding**: Not applicable (participants aware of feedback type)
- **Duration**: ~30-45 minutes (3 phases) or ~45-60 minutes (5 phases)

### 3.2 Experimental Conditions

#### 3.2.1 Feedback Conditions (3 levels)
1. **Control**: No feedback, tracking only
2. **Auditory**: Real-time adaptive audio feedback
3. **Visual**: Real-time visual position display

#### 3.2.2 Surface Conditions (2 levels)
1. **Hard Ground**: Firm, stable surface
2. **Foam Surface**: Compliant surface (6cm thickness)

#### 3.2.3 Phase Structure

**3-Phase Design (Retention Disabled)**:
| Phase | Feedback | Blocks | Jumps/Block | Purpose |
|-------|----------|--------|-------------|---------|
| 1 | Control | 2 (H,F) | 1-10 | Baseline measurement |
| 2 | Auditory/Visual | 2 (H,F) | 1-10 | First modality test |
| 3 | Visual/Auditory | 2 (H,F) | 1-10 | Second modality test |

**5-Phase Design (Retention Enabled)**:
| Phase | Feedback | Blocks | Jumps/Block | Purpose |
|-------|----------|--------|-------------|---------|
| 1 | Control | 2 (H,F) | 1-10 | Baseline measurement |
| 2 | Auditory/Visual | 2 (H,F) | 1-10 | First modality test |
| 3 | Control (Retention 1) | 2 (H,F) | 1-10 | Assess retention |
| 4 | Visual/Auditory | 2 (H,F) | 1-10 | Second modality test |
| 5 | Control (Retention 2) | 2 (H,F) | 1-10 | Assess retention |

*Note: H=Hard, F=Foam. Surface order is fixed (Hard → Foam) within each phase.*

### 3.3 Timing and Sequencing

#### 3.3.1 Block Ordering
1. **Surface Order**: Fixed progression (Hard → Foam)
2. **Feedback Order**: Configurable (counterbalanced)
3. **Jump Count**: User-configurable (1-10 per block)

#### 3.3.2 Rest Periods
- **Between Blocks**: Configurable 10-120 seconds
- **Between Jumps**: No rest (continuous within block)
- **Skip Option**: Available with minimum rest enforcement

## 4. Exercise Protocol

### 4.1 Jump Sequence Structure

#### 4.1.1 Phase 1 - Preparation/Jump
- **Maximum Duration**: 20 seconds
- **Metronome Cue**: Single tone at start
- **Instructions**: "Jump when ready, land on one leg"
- **Leg Alternation**: Right → Left → Right → Left
- **Termination**: Automatic on landing detection

#### 4.1.2 Phase 2 - Stabilization
- **Fixed Duration**: 8000ms (8 seconds)
- **Task**: "Maintain balance on landing leg"
- **Feedback Delivery**:
  - Control: Silent tracking
  - Auditory: Adaptive audio guidance
  - Visual: Live position display
- **Data Collection**: Full orientation and metadata

### 4.2 Feedback Specifications

#### 4.2.1 Auditory Feedback Details
```
Pitch Axis → Frequency Mapping (LINEAR):
  - Base: ~150Hz
  - Range: ~150–1550Hz (base + up to ~1400Hz with |pitchNorm|)
  - Normalization: pitchNorm = clamp( (pitch_deg × sensitivity) / 90°, -1..1 ) after deadzone scaling

Roll Axis → Stereo Panning (LINEAR):
  - Center: Balanced (equal L/R)
  - Panning: Channel amplitude ∝ rollNorm (after deadzone); dominance increases smoothly with |roll|
  - Saturation: Full channel dominance at |rollNorm|≈1 (with sensitivity 1.5 this corresponds to ~60° after deadzone)

Deadzone Behavior:
  - Inside threshold: pitchNorm and rollNorm → 0 (silence from feedback)
  - Boundary: Smooth transition as values exit deadzone
  - Adaptation: Auto-tightening over ~2s (initial 4.0°, factor 0.8)

Latency Characteristics (end-to-end):
  - IMU Sampling: 4kHz (0.25ms period)
  - Orientation Estimation + Mapping: sub-millisecond typical per cycle
  - Audio Output: ~1.0ms buffering (96kHz I2S, 32-sample buffers, 3 DMA)
  - Typical Aggregate: ~2–5ms; remains <10ms under expected load
```

#### 4.2.2 Visual Feedback Details
```
Display Configuration:
  - Position: ~2m distance, eye level
  - Size: Fullscreen overlay for visual blocks (or windowed in console views)
  - Background: Light (white) with subtle grid

Trace Visualization:
  - Current Point: Prominent red dot (~8px) with white border
  - Trail: Gradient path (blue→cyan→yellow→orange→red by recency)
  - Duration: ~1–3s depending on view (≈1s console, ≈3s fullscreen)
  
Coordinate Mapping:
  - X-axis: Roll (degrees)
  - Y-axis: Pitch (degrees)
  - Scaling: Auto-scaled to recent data with ~20% padding; centered at home

Deadzone Overlay (optional):
  - When provided, rectangular/circular overlays indicate thresholds for guidance only
  - No muting or gating is applied in visual mode
```

### 4.3 Surface Specifications

#### 4.3.1 Hard Surface
- Level, stable floor
- Non-slip but not excessively grippy
- Consistent across all trials

#### 4.3.2 Foam Surface
- Medium-density balance pad
- 6cm thickness standard
- Size: 50cm × 40cm minimum
- Check for compression between participants

## 5. Data Collection

### 5.1 Primary Measurements

#### 5.1.1 Orientation Data
- **Sampling Rate**: 100Hz
- **Components**: Pitch, Roll, Yaw (degrees)
- **Timestamp**: Millisecond precision
- **Reference**: Head-fixed coordinates

#### 5.1.2 Mode Segments
- **Preparation Mode**: Variable duration tracking
- **Stabilization Mode**: Fixed 8s measurement
- **Transitions**: Timestamped mode changes

#### 5.1.3 Feedback Metadata
- **Auditory Blocks**: Deadzone adaptation values
- **Visual Blocks**: Live streaming confirmation
- **Control Blocks**: Tracking-only verification

### 5.2 Derived Metrics

#### 5.2.1 Variance Analysis
- **Sliding Window**: Configurable 0.1-1.5s
- **Default Window**: 0.5s with 50% overlap
- **Time Series**: Variance progression over 8s
- **Group Comparisons**: Control vs Auditory vs Visual

#### 5.2.2 Comparative Metrics
- **Modality Effect**: (Control - Feedback) / Control × 100%
- **Surface Effect**: Foam performance vs Hard performance
- **Retention Score**: Post-feedback control vs baseline
- **Time to Stabilization**: First point where variance < threshold

## 6. Study Execution Flow

### 6.1 Setup Phase

#### 6.1.1 Participant Configuration
1. Enter anonymized participant code (e.g., `P001`)
2. Set jumps per block (1-10, slider)
3. Set rest duration (10-120s, slider)
4. Enable/disable retention blocks (checkbox)
5. Select feedback order:
   - Randomized (with seed)
   - Manual (Auditory-first or Visual-first)

#### 6.1.2 Study Summary Display
- Total phases: 3 or 5
- Total blocks: 6 or 10
- Estimated duration
- Feedback order confirmation

### 6.2 Execution Phase

#### 6.2.1 Pre-Block Setup
1. Display block information:
   - Phase name and number
   - Surface type
   - Feedback condition
   - Jump count
2. Position participant on surface
3. Start countdown (3 seconds)

#### 6.2.2 Block Execution
```
For each block:
  1. Initialize feedback system (audio/visual/none)
  2. For each jump (1 to N):
     a. Play preparation tone
     b. Monitor for jump detection
     c. On landing: Start 8s stabilization
     d. Deliver appropriate feedback
     e. Record all data streams
     f. Prepare for next jump
  3. Enforce rest period
  4. Transition to next block
```

#### 6.2.3 Visual Feedback Management
- Automatic fullscreen activation for visual blocks
- Service enables hybrid streaming
- Live tracking overlay appears
- Automatic disable after block completion

### 6.3 Results Phase

#### 6.3.1 Automatic Processing
1. Extract stabilization segments
2. Calculate variance with sliding window
3. Group by feedback condition
4. Generate visualizations

#### 6.3.2 Results Display
- **Variance Plot**:
  - 3 lines: Control, Auditory, Visual
  - X-axis: Time (0-8s)
  - Y-axis: Variance
  - Window size slider
- **Summary Statistics**:
  - Mean variance per condition
  - Improvement percentages
  - Surface comparisons

#### 6.3.3 Data Export
- Save to server database
- CSV export option
- Session upload with references

## 7. Data Analysis Methods

### 7.1 Variance Calculation

#### 7.1.1 Sliding Window Algorithm
```python
For each feedback condition:
  For each jump trial:
    1. Extract 8s stabilization (800 samples)
    2. Apply sliding window:
       - Window size: W (0.1-1.5s)
       - Step size: W/2 (50% overlap)
       - Calculate SD within each window
    3. Create variance time series
  
  Average across trials within condition
  Calculate 95% confidence intervals
```

### 7.2 Statistical Comparisons

#### 7.2.1 Primary Analyses
1. **Modality Comparison**: Paired t-tests or ANOVA
   - Control vs Auditory
   - Control vs Visual
   - Auditory vs Visual
2. **Surface × Feedback Interaction**: 2-way repeated measures ANOVA
3. **Retention Analysis** (if enabled): Pre vs Post feedback performance

#### 7.2.2 Effect Size Calculations
- Cohen's d for paired comparisons
- Partial eta-squared for ANOVA effects
- Percentage improvement metrics

## 8. Quality Control

### 8.1 Data Validation

#### 8.1.1 Jump Verification
- Confirm N valid jumps per block
- Verify landing detection
- Check 8s stabilization completeness
- Flag incomplete trials

#### 8.1.2 Streaming Verification
- **Visual Blocks**: Confirm hybrid mode active
- **Auditory Blocks**: Verify audio system enabled
- **All Blocks**: Check data recording integrity

### 8.2 Error Handling

| Issue | Detection | Resolution |
|-------|-----------|------------|
| Failed jump detection | No mode transition | Manual skip option |
| Incomplete stabilization | <800 samples | Exclude from analysis |
| Visual feedback lag | Frame rate <60Hz | Alert user, continue |
| BLE disconnection | Connection lost | Pause and reconnect |

## 9. Server Integration

### 9.1 Data Upload Flow

#### 9.1.1 Session Upload (Phase 1)
```javascript
For each exercise block:
  1. Upload session via SessionUploadService
  2. Receive session ID
  3. Store reference (session_1 to session_10)
```

#### 9.1.2 Study Upload (Phase 2)
```javascript
Study data structure:
{
  participantId: string, // anonymized code only (e.g., P001)
  setupConfig: {
    jumpsPerBlock: number,
    restDurationSeconds: number,
    retentionEnabled: boolean,
    feedbackOrder: string,
    orderSelection: string,
    randomizationSeed?: number
  },
  sessionReferences: {
    session_1: id, // Control - Hard
    session_2: id, // Control - Foam
    // ... up to session_10
  },
  restBlocks: [...],
  completionTime: timestamp
}
```

### 9.2 History Features

#### 9.2.1 Study List
- Participant filter
- Date range filter
- Configuration display
- Quick actions (view, delete)

#### 9.2.2 Overall Analysis
- Multi-participant selection
- Aggregate variance calculations
- Combined visualizations
- Export capabilities

## 10. Safety Considerations

### 10.1 Participant Safety

#### 10.1.1 Screening
- No recent injuries
- Ability to perform single-leg jumps
- No vestibular disorders
- Normal or corrected vision (for visual feedback)

#### 10.1.2 Environment
- Clear jump area (2m radius)
- Stable foam pad placement
- Proper screen positioning
- Emergency stop protocol

### 10.2 Fatigue Management
- Configurable jump counts (1-10)
- Mandatory rest periods
- Option to pause between jumps
- Maximum session duration: 60 minutes

## 11. Study Design Rationale

### 11.1 Feedback Modality Selection

**Decision**: Compare auditory and visual feedback against control.

**Rationale**:
- **Clinical Relevance**: Both modalities used in rehabilitation
- **Processing Pathways**: Tests different sensory integration routes
- **Cognitive Load**: Visual may compete with visual balance cues
- **Practical Application**: Determines optimal feedback for training

### 11.2 Fixed Surface Order

**Decision**: Hard surface always precedes foam within each phase.

**Rationale**:
- **Safety**: Easier surface first reduces injury risk
- **Warm-up Effect**: Progressive difficulty
- **Consistency**: Same order for all participants
- **Analysis Simplicity**: No surface order interactions

### 11.3 8-Second Stabilization Window

**Decision**: Measure full 8 seconds post-landing.

**Rationale**:
- **Complete Recovery**: Captures entire stabilization curve
- **Comparison**: Matches other balance studies
- **Statistical Power**: More data points for variance calculation
- **Clinical Relevance**: Real-world balance recovery timeframe

### 11.4 Configurable Jump Count

**Decision**: Allow 1-10 jumps per block.

**Rationale**:
- **Flexibility**: Adapt to participant capabilities
- **Pilot Testing**: Find optimal trial count
- **Fatigue Balance**: More trials vs freshness
- **Time Management**: Adjust study duration

### 11.5 Optional Retention Phases

**Decision**: Make retention testing optional.

**Rationale**:
- **Study Focus**: Some research questions don't need retention
- **Time Efficiency**: Shorter protocol when not needed
- **Participant Burden**: Reduce fatigue for basic comparisons
- **Flexibility**: Enable both designs

## Document Revision History

- **Version 1.0.0** (2025-08-20): Initial protocol specification
  - Adapted from Stabilizing Jumps V2 framework
  - Added multimodal feedback comparisons
  - Implemented configurable parameters
  - Integrated with existing infrastructure
