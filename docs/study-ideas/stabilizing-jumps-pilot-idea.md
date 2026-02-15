# Stabilizing Jumps Pilot Study - Idea Archive

> **Study Type**: Balance Recovery Assessment with Counterbalanced Design
> **Status**: Study idea archive (not validated for execution)
> **Privacy Note**: Keep only anonymized identifiers (for example `session_<id>`), and no personal data.

## 1. Executive Summary

### 1.1 Study Objectives

The Stabilizing Jumps Pilot Study investigates the immediate utility of real-time adaptive audio feedback for balance recovery following single-leg jumps onto an unstable surface. This protocol uses an Airrex balance pad with eyes open and hands crossed to create conditions where proprioceptive feedback is reduced while visual feedback remains available, allowing assessment of audio feedback utility in a challenging yet safe environment.

**Primary Research Question:**
Does real-time adaptive audio feedback provide usable information during the critical stabilization phase after single-leg jump landings onto an unstable surface?

**Key Hypotheses:**
- **H1**: Real-time audio feedback improves balance recovery performance compared to no-feedback condition
- **H2**: Feedback benefits emerge during the stabilization phase following landing
- **H3**: Participants can consciously use feedback information during the landing phase

### 1.2 Study Design Overview

- **Design Type**: Counterbalanced between-subjects design (ABA vs AAB)
- **Surface**: Airrex balance pad placed on hard ground
- **Jump Mechanics**: Participants jump FROM hard ground ONTO the pad (30-50cm distance)
- **Eyes Condition**: Eyes open throughout
- **Hands Position**: Hands crossed over chest
- **Group Assignment**: Random assignment to Group 1 (ABA) or Group 2 (AAB)
- **Total Jumps**: 24 jumps per participant (3 blocks × 8 jumps)
- **Duration**: ~50 minutes including warmup

### 1.3 Key Measurements

- **Primary Outcome**: Roll axis standard deviation during 10-second post-landing stabilization
- **Secondary Outcomes**:
  - Temporal feedback utility (participant-reported timing)
  - Foot touch events (when non-landing foot is used for stability)
  - Subjective feedback usefulness ratings
  - Product evaluation and user experience

### 1.4 Study Rationale

**Why Airrex Balance Pad:**
- Reduces proprioceptive feedback from the support surface
- Creates unstable landing condition that challenges balance systems
- Allows safe execution with eyes open
- Optimal difficulty level for demonstrating feedback utility

**Why Eyes Open with Hands Crossed:**
- Eyes open: Safer than eyes-closed condition, accessible to more participants
- Hands crossed: Eliminates arm compensation, increases postural challenge
- Foam pad: Reduces foot/ankle proprioception despite available vision
- Combined condition creates environment where audio feedback can provide additional benefit

**Safety Considerations:**
- Video recording to document stabilization attempts
- Clear landing area (2m radius)
- Practice jumps during warmup to build confidence and technique
- Observer present for safety monitoring

## 2. Device Configuration

### 2.1 Hardware Setup

#### 2.1.1 Sensor Configuration

- **IMU Type**: Dual LSM6DSV16X sensors
- **Mounting Position**: Ear level (bilateral placement)
- **Sampling Rate**: 3840Hz native, 4kHz sensor fusion
- **Data Recording Rate**: 70Hz downsampled for recording
- **Audio Feedback**: Real-time (no delay from sensor fusion)
- **Microcontroller**: ESP32-S3 with dual-core architecture
- **Form Factor**: Lightweight bone conduction headphones (similar to Shokz), band runs from ear to ear behind the head

#### 2.1.2 Feedback Systems

- **Audio Feedback**: Stereo audio via bone conduction or earphones (roll-based: right tilt → right ear, left tilt → left ear)
- **Adaptive Deadzone**: When stable (in center), no audio is heard. Feedback only triggers when balance is lost (outside deadzone). Deadzone automatically adapts to individual performance.
- **Audio Latency**: <10ms from orientation change to audio output
- **Metronome System**: Phase-based timing cues
- **Vibrotactile**: Not used in this protocol

### 2.2 Software Architecture

#### 2.2.1 Data Streaming

- **Protocol**: Binary streaming over Bluetooth Low Energy (BLE)
- **Service UUID**: `12345678-1234-5678-1234-56789abcdef0`
- **Data Characteristics**:
  - Orientation data (16-byte packets)
  - Home position tracking (16-byte packets)
  - Deadzone adaptation (16-byte packets)
- **Streaming Mode**: Hybrid (live + batch recording)

#### 2.2.2 Jump Detection System

- **Algorithm**: JumpLandingDetector with exponential moving average (EMA) filtering
- **State Machine**: WAITING → PUSH_OFF → AIRBORNE → LANDED
- **Update Rate**: 100Hz for state transition checks
- **EMA Time Constant**: ~20ms for acceleration filtering

#### 2.2.3 Adaptive Feedback System

- **Type**: Adaptive rectangular deadzone
- **Adaptation Algorithm**: Exponential moving average with configurable factor
- **Audio Mapping**: Roll-based stereo balance (head tilt right → right ear, head tilt left → left ear)
- **Real-time Updates**: Continuous adaptation during stabilization phase

## 3. Study Design

### 3.1 Overview

- **Design Type**: Counterbalanced between-subjects design
- **Group Assignment**: Random assignment to Group 1 (ABA) or Group 2 (AAB)
- **Surface**: Airrex balance pad on hard ground
- **Jump Mechanics**: From hard ground onto pad (30-50cm distance)
- **Eyes Condition**: Eyes open throughout
- **Hands Position**: Crossed over chest
- **Randomization**: Group assignment randomized
- **Blinding**: Not applicable (participants aware of feedback presence)
- **Total Duration**: Approximately 50 minutes per participant (including warmup)

### 3.2 Experimental Conditions

#### 3.2.1 Surface Condition

**Airrex Balance Pad on Hard Ground:**
- Pad placed on firm, stable laboratory floor
- Pad positioned 30-50cm in front of participant starting position
- Participant starts on hard ground, jumps ONTO the pad
- Same pad placement distance for all participants
- Clear 2m radius landing area

**Airrex Balance Pad Specifications:**
- Standard balance foam pad
- Dimensions: Approximately 50 × 41 × 6 cm
- Creates unstable surface that reduces proprioceptive feedback

#### 3.2.2 Jump Mechanics

**Starting Position:**
- Participant stands on hard ground
- Airrex pad placed 30-50cm in front
- Hands crossed over chest
- Eyes open

**Jump Execution:**
- Jump FROM hard ground
- Land ONTO Airrex pad with one foot
- Maintain balance on pad for 10 seconds
- Eyes remain open, hands remain crossed

**Between Jumps:**
- Step off pad, return to hard ground starting position
- Alternate legs for each jump

#### 3.2.3 Eyes and Hands Conditions

**Eyes Open:**
- Visual feedback available throughout
- Maintains safety while foam pad provides proprioceptive challenge
- Participants instructed to look forward during stabilization

**Hands Crossed:**
- Arms crossed over chest throughout jump and stabilization
- Eliminates arm compensation strategies
- Increases postural control challenge

#### 3.2.4 Feedback Conditions (2 levels)

1. **With Feedback (B)**: Real-time adaptive audio feedback during stabilization
2. **Without Feedback (A)**: No audio feedback, tracking only

#### 3.2.5 Group Designs

**Group 1 (A-B-A Design):**

| Block | Feedback | Jumps | Phase | Purpose |
|-------|----------|-------|-------|---------|
| 1 | No | 8 | Baseline (A₁) | Establish baseline performance |
| 2 | Yes | 8 | Feedback (B) | Test feedback effects |
| 3 | No | 8 | Retention (A₂) | Assess learning retention |

**Group 2 (A-A-B Design):**

| Block | Feedback | Jumps | Phase | Purpose |
|-------|----------|-------|-------|---------|
| 1 | No | 8 | Baseline (A₁) | Establish baseline performance |
| 2 | No | 8 | Control (A₂) | Control for practice effects |
| 3 | Yes | 8 | Feedback (B) | Test feedback effectiveness |

**Design Rationale:**
- **Counterbalancing**: Controls for order effects and practice effects
- **Group 1**: Tests retention and learning after feedback exposure
- **Group 2**: Isolates true feedback benefit from practice effects
- **8 jumps per block**: Sufficient data while managing fatigue

### 3.3 Timing and Sequencing

#### 3.3.1 Block Ordering Rules

1. **Primary Rule**: Phase order determined by group assignment (ABA or AAB)
2. **Leg Alternation**: Right → Left → Right → Left → Right → Left → Right → Left
3. **Rest Enforcement**: 1.5-2 minutes mandatory between blocks

#### 3.3.2 Rest Periods

- **Between Blocks**: 1.5-2 minutes mandatory rest
- **Within Blocks**: No rest between individual jumps
- **Skip Option**: Not available (minimum rest enforced for safety and consistency)

## 4. Exercise Protocol

### 4.1 Jump Sequence Structure

#### 4.1.1 Phase 1 - Preparation/Jump Phase

- **Maximum Duration**: 20 seconds
- **Metronome Cue**: Single tone at 300ms (440Hz, A4 note)
- **Instructions**: "Jump when ready after the tone, from hard ground onto the pad, hands crossed over chest, eyes open"
- **Starting Position**: Standing on hard ground, hands crossed over chest
- **Target**: Airrex pad 30-50cm in front
- **Leg Alternation**: Right → Left → Right → Left → Right → Left → Right → Left
- **Phase Termination**: Automatic on landing detection
- **Data Collection**: Tracking mode only (no feedback)

#### 4.1.2 Phase 2 - Stabilization Phase

- **Fixed Duration**: 10000ms (10 seconds)
- **Metronome Cue**: Single tone at 100ms (200Hz)
- **Task**: "Maintain balance on landing leg on the pad, hands crossed over chest, eyes open"
- **Hands Position**: Crossed over chest throughout
- **Eyes**: Remain open, looking forward
- **Feedback Mode**:
  - With Feedback: Adaptive audio guidance
  - Without Feedback: Silent tracking
- **Data Collection**: Full orientation, home position, and deadzone tracking
- **Video Recording**: Active to document foot touch events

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
Tone Frequency:            400Hz (constant)
Balance Mapping:           Left-Right stereo based on roll axis
                          (right tilt → right ear, left tilt → left ear)
Amplitude Mapping:         Tilt magnitude controls volume
Deadzone Behavior:         Silent within deadzone
```

## 5. Data Collection

### 5.1 Primary Measurements

#### 5.1.1 Orientation Data

- **Sampling Rate**: 70Hz (downsampled from 4kHz sensor fusion)
- **Components**: Pitch, Roll, Yaw (degrees)
- **Reference Frame**: Head-fixed coordinate system
- **Timestamp Resolution**: Millisecond precision

#### 5.1.2 Home Position Tracking

- **Update Rate**: 10Hz during stabilization
- **Algorithm**: EMA-based dynamic tracking
- **Time Constant**: 30 seconds (gradual adaptation)
- **Manual Reset**: Set at study beginning on hard ground (before jumping onto pad)

#### 5.1.3 Deadzone Adaptation (Feedback Conditions Only)

- **Update Rate**: 10Hz
- **Components**: Pitch threshold, Roll threshold
- **Storage**: Time-series for adaptation analysis

#### 5.1.4 Foot Touch Events

- **Recording Method**: Video analysis post-session
- **Documentation**: Timestamp and count of non-landing foot touches
- **Definition**: Any instance where the non-landing foot contacts the ground or pad for stability
- **Analysis**: Per-jump and per-condition aggregation

### 5.2 Derived Metrics

#### 5.2.1 Stabilization Metrics

- **Roll Standard Deviation**: Primary metric calculated over 10-second window
- **Temporal Analysis**: Exploratory analysis of time-dependent effects
- **Pitch Standard Deviation**: Secondary metric
- **Combined Stability Score**: √(SD²_pitch + SD²_roll)
- **Peak Roll Deviation**: Maximum lateral displacement during stabilization
- **Foot Touch Count**: Number of stability-assist touches per jump

#### 5.2.2 True Feedback Effect: Crossover Difference-in-Differences Analysis

The pilot uses a strict ABA vs AAB counterbalanced design where the "with feedback" block for one group always runs in parallel with a "no feedback" block in the other group. This enables a rigorous difference-in-differences (DiD) analysis to isolate the causal effect of feedback while controlling for practice effects, fatigue, and temporal trends.

##### Statistical Pipeline

**Step 1: Per-Jump Metrics**
- For every jump, compute the 10-second roll SD using sliding window analysis
- Aggregate each participant's eight jumps per phase into a mean curve SD_g,phase(t) for every group g ∈ {ABA, AAB} and phase ∈ {1,2,3}

**Step 2: Normalize Within Participant (Sequential Normalization)**
- Convert each phase curve to an "improvement" relative to the participant's **immediately preceding** no-feedback block
- For Phase 2: baseline is Phase 1 for both groups
- For Phase 3: baseline is Phase 2 (captures marginal effect of intervention switch)
- Formula: I_g,phase(t) = [SD_g,reference(t) − SD_g,phase(t)] / SD_g,reference(t)
- Lower SD is better, so positive improvement = reduced sway

**Rationale for Sequential Normalization:**
Sequential normalization makes each DiD contrast purely about the intervention introduced at that moment, not the entire history. When Group 2 enters Phase 3, their reference is their just-completed no-feedback block (Phase 2), so Δ₃ reflects "what changed when we flipped feedback on right now" after accounting for cumulative practice. Re-baselining everything to Phase 1 would conflate accumulating practice gains with the immediate feedback switch.

**Step 3: Phase 2 Difference-in-Differences**
When Group 1 (ABA) receives feedback and Group 2 (AAB) does not:

```
Δ₂(t) = [I_ABA,Phase2(t)] − [I_AAB,Phase2(t)]
      = ([SD_ABA,1 − SD_ABA,2] / SD_ABA,1) − ([SD_AAB,1 − SD_AAB,2] / SD_AAB,1)
```

This isolates the immediate feedback benefit by removing the practice gains both groups share up to that point.

**Step 4: Phase 3 Difference-in-Differences**
When Group 2 (AAB) switches to feedback and Group 1 (ABA) returns to no feedback:

```
Δ₃(t) = [I_AAB,Phase3(t)] − [I_ABA,Phase3(t)]
      = ([SD_AAB,2 − SD_AAB,3] / SD_AAB,2) − ([SD_ABA,2 − SD_ABA,3] / SD_ABA,2)
```

The first term is "turn feedback on now," the second is "turn feedback off now," so their difference removes pure time/order effects.

**Step 5: Pool into True Feedback Effect**
Combine the two contrasts using precision-weighted (inverse-variance) pooling:

```
TrueFeedback(t) = (w₂ · Δ₂(t) + w₃ · Δ₃(t)) / (w₂ + w₃)

where:
  w₂ = 1 / SE²_Δ₂(t)  (inverse variance weight for Phase 2)
  w₃ = 1 / SE²_Δ₃(t)  (inverse variance weight for Phase 3)
```

**Step 6: Time Window Aggregation**
Report both time-resolved curves and block-level summaries for biomechanical phases:
- **Initial Catch** (0-2s): Landing stabilization
- **Early Balance** (2-4s): Active correction
- **Mid Balance** (4-6s): Settled sway
- **Late Balance** (6-8s): Continued stabilization
- **Extended Phase** (8-10s): Final stabilization period

##### Statistical Inference

**Standard Errors:**
- Two-sample t-tests at each time point for Δ₂ and Δ₃
- Pooled standard errors for TrueFeedback using precision weighting
- 95% confidence intervals: mean ± 1.96 × SE

**Hypothesis Testing:**
- Null hypothesis: TrueFeedback(t) = 0 (no effect of feedback)
- Significance level: α = 0.05
- Multiple testing: Report window-level p-values to reduce false positives

**Effect Size:**
Interpret TrueFeedback as percentage improvement:
- Positive values: Feedback reduces sway (improves stability)
- Negative values: Feedback increases sway (impairs stability)
- Example: TrueFeedback = 0.15 means 15% reduction in SD attributable to feedback

##### Carryover Diagnostics

**Control Group Carryover Check:**
```
Carryover_control(t) = SD_AAB,3(t) − SD_AAB,1(t)
```
Expected: ≈0 or negative (practice only). Confirms repeated no-feedback blocks follow practice trends.

**Feedback Retention Check:**
```
Retention_feedback(t) = SD_ABA,3(t) − SD_ABA,1(t)
```
Expected: Better than carryover control if feedback learning persists after removal.

**Phase 1 Equivalence Test:**
Two-sample t-test comparing ABA vs AAB baseline means. Groups should be equivalent (p > 0.05) to validate randomization.

**Delta Agreement:**
Correlation between Δ₂ and Δ₃ curves. Good agreement (r > 0.7, low mean absolute difference) validates consistency of feedback effect across phases.

##### Binary Outcomes Analysis

For foot-touch counts, mirror the DiD logic using proportions:
1. Compute per-participant touch rates in each phase
2. Derive improvements (reduction in touch rate)
3. Run DiD with two-proportion standard errors
4. Pool using same precision-weighted approach

##### Alternative View: Baseline Normalization

As a secondary analysis for clinical reporting, compute all improvements relative to Phase 1 baseline:
```
I_g,phase(t) = [SD_g,Phase1(t) − SD_g,phase(t)] / SD_g,Phase1(t)
```

This shows **total improvement from baseline** but conflates practice effects with feedback effects. Sequential normalization remains the primary causal estimator.

##### Implementation

- **Analyzer**: `CrossoverDiDAnalyzer` (app/lib/services/crossover_did_analyzer.dart)
- **Binary Outcomes**: `CrossoverBinaryDiDAnalyzer` (app/lib/services/crossover_did_binary_analyzer.dart)
- **UI**: V3 true feedback screen with time-resolved plots, window summaries, and diagnostics panel

## 6. Study Execution Flow

### 6.1 Warmup Protocol (15 minutes)

**Critical Importance:** The warmup is essential for participants to understand and learn to use the audio feedback. Without proper familiarization, results will be invalid.

#### 6.1.1 Device Familiarization (5 minutes)

1. **Initial Orientation**: Participant wears VestiCore headset
2. **Feedback Introduction**: Comprehensive explanation of audio feedback system
   - Real-time audio feedback demonstration
   - Live visual feedback on screen for understanding feedback mapping
   - Practice head movements to experience audio-orientation coupling
3. **Feedback Interpretation**: How to read and use the information
   - Understanding roll-based stereo balance (right tilt → right ear, left tilt → left ear)
   - Understanding that stronger tilt produces louder tone
   - Understanding the deadzone: stable center position = no tone, leaving deadzone = feedback starts
   - Learning that deadzone adapts to performance (gets smaller as you improve)
4. **Comfort Adjustment**: Ensure proper headset fit and comfort

#### 6.1.2 Practice Exercises (8 minutes)

**Goal:** Build competency in using audio feedback for balance tasks

1. **Static Balance on Hard Ground (2 minutes)**
   - Two-foot stance with feedback
   - Narrow stance with feedback
   - Single-leg stance with eyes open
   - Learn to stay in the deadzone (no audio) = better balance

2. **Static Balance on Foam Pad (2 minutes)**
   - Two-foot stance on Airrex pad with feedback
   - Single-leg stance on pad with eyes open
   - Experience increased challenge with reduced proprioception

3. **Dynamic Balance (2 minutes)**
   - Weight shifts with feedback (on hard ground and pad)
   - Controlled leaning with recovery

4. **Practice Jumps (2 minutes)**
   - 4-6 practice jumps from hard ground onto pad
   - Eyes open, hands crossed over chest
   - With audio feedback
   - Build confidence in landing technique
   - Experience feedback during landing and stabilization phase

#### 6.1.3 Instructions and Break (2 minutes)

1. **Protocol Explanation**: Detailed study instructions
2. **Safety Briefing**: Observer presence, foot touch documentation
3. **Questions and Clarification**: Address participant concerns
4. **Final Check**: Confirm participant comfort and understanding

### 6.2 Setup Phase

#### 6.2.1 Participant Configuration

1. Enter unique participant ID
2. Random assignment to Group 1 (ABA) or Group 2 (AAB)
3. Configure surface (Airrex pad on hard ground)
4. Confirm eyes-open, hands-crossed condition
5. Verify 1.5-2 minute rest periods
6. Set leg preference for alternation pattern

#### 6.2.2 Device Preparation

1. Power on VestiCore headset
2. Establish BLE connection
3. Calibrate IMU sensors on hard ground (not on foam pad)
4. Set initial home position on hard ground
5. Verify audio feedback system
6. Confirm video recording setup

#### 6.2.3 Environment Setup

1. Place Airrex pad 30-50cm from starting position on hard ground
2. Mark starting position on floor
3. Clear 2m radius landing area
4. Position camera for side/rear view (45 degrees)
5. Start video recording system
6. Observer positioned for safety monitoring

### 6.3 Execution Phase

#### 6.3.1 Pre-Block Procedures

1. Position participant on hard ground at marked starting position
2. Position Airrex pad 30-50cm in front
3. Confirm hands crossed over chest
4. Confirm eyes open throughout
5. Ensure proper single-leg jump readiness
6. Confirm leg alternation pattern
7. Remind participant about observer presence

#### 6.3.2 Jump Execution Sequence

```
For each block (1-3):
  1. Display block information (feedback status, phase)
  2. Countdown (3 seconds)
  3. For each jump (1-8):
     a. Participant stands on hard ground, hands crossed
     b. Play preparation tone (440Hz)
     c. Participant jumps from hard ground onto Airrex pad
     d. Monitor for jump detection
     e. On landing: Play stabilization tone (200Hz)
     f. Record 10 seconds of stabilization on pad
     g. Document any foot touches via video
     h. Participant steps off pad, returns to starting position
     i. Prepare for next jump (alternate leg)
  4. If not final block: Enforce 1.5-2 minute rest
```

#### 6.3.3 Progress Tracking

- Real-time progress display showing current jump/block
- Video recording active throughout
- Observer monitoring for safety
- Option to pause between jumps (emergency only)
- Cancellation with partial data save capability

### 6.4 Post-Session Data Collection

#### 6.4.1 Video Analysis

1. Review video recording
2. Document foot touch events per jump
3. Note timestamp of each foot touch
4. Record count per jump
5. Add annotations for any unusual events

#### 6.4.2 Questionnaire Administration

1. Administer feedback utility questionnaire (see Section 7)
2. Record responses immediately after session
3. Allow time for reflection and detailed answers
4. Clarify any questions participant has about questionnaire items

## 7. Questionnaire Design

### 7.1 Feedback Utility Assessment

**Administered immediately after completing all jumps**

#### 7.1.1 Temporal Feedback Utility (Slider)

**Question:** "During the 10-second stabilization phase, at what point did the audio feedback become most useful to you?"

**Response Format:** Slider from 0 to 10 seconds
- 0 seconds = Immediately at landing
- 10 seconds = End of stabilization period
- Participant can mark exact time point

**Follow-up (Open Text):** "Please describe why you found the feedback most useful at this time point."

#### 7.1.2 Immediate Utility (Likert Scale)

**Question:** "I could use the audio feedback information right at the moment of landing."

**Scale:** 1 (Strongly Disagree) to 7 (Strongly Agree)

#### 7.1.3 Subjective Stability Improvement (Likert Scale)

**Question:** "The audio feedback helped me feel more stable during the landing."

**Scale:** 1 (Strongly Disagree) to 7 (Strongly Agree)

#### 7.1.4 Learning Effect (Likert Scale)

**Question:** "The audio feedback helped me learn what stable balance feels like."

**Scale:** 1 (Strongly Disagree) to 7 (Strongly Agree)

#### 7.1.5 Distraction Level (Likert Scale)

**Question:** "The audio feedback was distracting during the landing."

**Scale:** 1 (Strongly Disagree) to 7 (Strongly Agree)

#### 7.1.6 Cognitive Load (Likert Scale)

**Question:** "It was easy to understand and use the audio feedback information."

**Scale:** 1 (Strongly Disagree) to 7 (Strongly Agree)

### 7.2 Product Evaluation

#### 7.2.1 Overall Usefulness (Likert Scale)

**Question:** "Overall, I found the audio feedback system useful for balance training."

**Scale:** 1 (Strongly Disagree) to 7 (Strongly Agree)

#### 7.2.2 Future Use Intent (Likert Scale)

**Question:** "I would use this device for my own balance training."

**Scale:** 1 (Strongly Disagree) to 7 (Strongly Agree)

#### 7.2.3 Recommendation Intent (Likert Scale)

**Question:** "I would recommend this device to others for balance training."

**Scale:** 1 (Strongly Disagree) to 7 (Strongly Agree)

### 7.3 Open-Ended Feedback

#### 7.3.1 Software Improvements

**Question:** "What improvements would you suggest for the software or feedback system?"

**Response Format:** Open text

#### 7.3.2 Hardware Improvements

**Question:** "What improvements would you suggest for the headset hardware?"

**Response Format:** Open text

#### 7.3.3 General Feedback

**Question:** "Do you have any other comments or suggestions about the device or study experience?"

**Response Format:** Open text

### 7.4 Demographics (Optional)

- Age
- Gender
- Previous balance training experience
- Athletic background
- Previous experience with audio feedback systems

## 8. Safety Considerations

### 8.1 Participant Safety

#### 8.1.1 Pre-Study Screening

**Inclusion Criteria:**
- Adults (18+ years old)
- Able to perform single-leg jumps safely
- No contraindications to exercise

**Exclusion Criteria:**
- Recent lower extremity injuries (within 6 months)
- Active vestibular or balance disorders
- Cardiovascular contraindications to exercise
- Conditions that impair proprioception or balance
- Pregnancy (if balance or fall risk is concern)

#### 8.1.2 Environmental Safety

- Clear jump area (2m radius minimum)
- Airrex pad securely positioned on hard ground
- Proper floor surface (hard, level, non-slip)
- Adequate lighting
- Emergency stop protocol established
- First aid kit available

#### 8.1.3 Observer Protocol

**Responsibilities:**
- Present in room during all jumps
- Monitor participant stability throughout jumps
- Ready to provide verbal guidance if needed
- Clear communication with participant

**Intervention Criteria:**
- Participant requests assistance
- Any signs of distress or discomfort

### 8.2 Protocol Limits

#### 8.2.1 Maximum Exposure

- **Jumps per Block**: 8 jumps (alternating legs)
- **Total Jumps**: 24 per participant
  - Block 1: 8 jumps
  - Block 2: 8 jumps
  - Block 3: 8 jumps
- **Practice Jumps**: 4-6 during warmup (not recorded)
- **Rest Enforcement**: Minimum 1.5 minutes between all blocks
- **Session Duration**: Maximum 50 minutes total (including warmup)

#### 8.2.2 Fatigue Management

- Monitor for signs of fatigue between blocks
- Allow extended rest if requested
- Option to discontinue if participant shows excessive fatigue
- Discontinuation criteria clearly defined

#### 8.2.3 Discontinuation Criteria

**Study will be terminated for a participant if:**
- Participant requests to stop
- Participant shows signs of excessive fatigue
- Participant experiences pain or discomfort
- Participant has multiple near-falls (>3 within one block)
- Observer judges continuation unsafe
- Technical failure of device or video recording

### 8.3 Data Protection

- Anonymized participant IDs only
- Secure data transmission via encrypted BLE
- Local data backup before upload
- Video recordings stored securely with restricted access
- GDPR-compliant data handling procedures
- Participant right to withdraw data

## 9. Data Analysis Methods

### 9.1 Stabilization Analysis

#### 9.1.1 Data Preprocessing

1. **Segment Extraction**: Isolate 10-second post-landing periods
2. **Outlier Detection**: Flag jumps with incomplete data or excessive foot touches
3. **Baseline Correction**: Reference to home position
4. **Filtering**: Optional low-pass filter (10Hz cutoff)

#### 9.1.2 Statistical Calculations

**Per Jump Metrics:**
- Roll standard deviation (10-second window)
- Pitch standard deviation (10-second window)
- Combined stability: √(σ²_pitch + σ²_roll)
- Foot touch count

**Per Condition Aggregation:**
- Average across 8 jumps per block
- Calculate 95% confidence intervals
- Within-subject comparisons

#### 9.1.3 Group Comparisons

**Primary Analysis:**
- Group 1 (ABA): Compare A₁ vs B vs A₂
- Group 2 (AAB): Compare A₁ vs A₂ vs B
- Between-group interaction to isolate true feedback effect

**Secondary Analysis:**
- Temporal progression within 10-second window
- Foot touch correlation with stability metrics
- Learning effects across sequential jumps

### 9.2 Questionnaire Analysis

#### 9.2.1 Quantitative Analysis

- Calculate mean and standard deviation for Likert scale items
- Frequency distribution analysis for temporal slider
- Correlation between temporal slider and stability metrics
- Group comparisons (ABA vs AAB) on questionnaire responses

#### 9.2.2 Qualitative Analysis

- Thematic analysis of open-ended responses
- Categorize feedback into themes (software, hardware, general)
- Identify common suggestions and concerns
- Extract quotes for illustrative examples

### 9.3 Visualization Components

#### 9.3.1 Primary Visualizations

1. **Group Comparison Charts**: Bar charts comparing A₁, A₂, B conditions for each group
2. **Temporal Progression**: Line plots showing stability over 10-second window
3. **Foot Touch Analysis**: Correlation between foot touches and stability
4. **Questionnaire Results**: Distribution plots for Likert scale responses
5. **Temporal Slider Heatmap**: Distribution of reported useful feedback timing

#### 9.3.2 Secondary Visualizations

1. **Learning Curves**: Performance across sequential jumps
2. **Individual Participant Plots**: Trajectory for each participant
3. **Correlation Matrix**: Relationships between metrics and questionnaire items

## 10. Quality Control

### 10.1 Data Validation

#### 10.1.1 Jump Detection Verification

- Confirm 8 valid jumps per block
- Verify flight time within 300-1200ms range
- Check landing detection timing
- Flag anomalous acceleration patterns

#### 10.1.2 Data Completeness Checks

**Required per jump:**
- Preparation phase: Variable duration, max 20 seconds
- Stabilization phase: Exactly 700 samples (10 seconds @ 70Hz)
- Mode transitions: Clean 0→1 transition with jump_end_event
- Metadata integrity: Timestamps, mode indices, transition reasons
- Video recording: Clear view of participant and foot contacts

#### 10.1.3 Video Recording Quality

- Verify video capture for entire session
- Confirm clear view of landing leg and non-landing foot
- Check audio/video synchronization with device data
- Backup video file immediately after session

### 10.2 Error Handling

#### 10.2.1 Common Issues and Solutions

| Issue | Detection | Resolution |
|-------|-----------|------------|
| Failed jump detection | No mode transition | Manual retry, mark as invalid |
| Incomplete stabilization | <1000 samples | Exclude from analysis |
| Device disconnection | BLE connection lost | Resume from last completed jump |
| Double jump | Multiple detections <2s | Use first detection only |
| Video recording failure | Missing footage | Restart recording, document limitation |
| Excessive foot touches | >5 touches per jump | Document, consider excluding jump |

#### 10.2.2 Data Recovery Protocols

1. **Partial Session**: Save completed jumps, allow continuation
2. **Corrupted Data**: Flag and exclude, maintain trial count
3. **Sensor Drift**: Re-calibration between blocks if needed
4. **Missing Metadata**: Reconstruct from binary data if possible
5. **Video Loss**: Document limitation, continue with sensor data only

## 11. Study Design Rationale

### 11.1 Surface Selection: Airrex Balance Pad

**Decision:** Use Airrex balance pad placed on hard ground

**Rationale:**
- **Reduces Proprioceptive Feedback**: Foam surface decreases foot/ankle proprioception
- **Maintains Safety**: Eyes open allows safe execution for broader participant range
- **Optimal Difficulty**: Creates challenging condition without excessive fall risk
- **Demonstrates Feedback Utility**: Audio feedback can provide additional benefit despite available vision

### 11.2 Eyes Open with Hands Crossed

**Decision:** Eyes open throughout, hands crossed over chest

**Rationale:**
- **Safety and Accessibility**: Eyes open reduces fall risk, allows more participants to complete protocol
- **Hands Crossed**: Eliminates arm compensation, increases postural challenge
- **Combined Challenge**: Foam pad + hands crossed creates environment where audio feedback provides measurable benefit
- **Real-World Relevance**: Tests feedback utility in realistic conditions with available vision

### 11.3 Jump Mechanics: Hard Ground to Foam Pad

**Decision:** Jump FROM hard ground ONTO foam pad (30-50cm distance)

**Rationale:**
- **Calibration Stability**: Home position set on stable surface (hard ground)
- **Consistent Starting Position**: Hard ground provides stable, repeatable starting condition
- **Landing Challenge**: Transition to unstable surface during landing creates proprioceptive challenge
- **Safety**: Starting on hard ground provides stable push-off platform

### 11.4 Stabilization Window Duration

**Decision:** 10-second stabilization measurement

**Rationale:**
- **Captures Critical Period**: Sufficient time to observe stabilization effects
- **Fatigue Management**: Shorter than initial protocol, reduces cumulative fatigue
- **Temporal Analysis**: Adequate data for time-resolved feedback utility assessment

### 11.5 Counterbalanced Design Implementation

**Decision:** Implement ABA/AAB between-subjects design with 8 jumps per block

**Rationale:**
- **Order Effect Control**: ABA alone may show retention effects masking feedback benefits
- **Practice Effect Isolation**: AAB demonstrates feedback benefit beyond practice
- **Scientific Rigor**: Counterbalancing separates learning from feedback effects
- **Clear Interpretation**: Group interaction isolates true feedback effect
- **Adequate Sample Size**: 8 jumps per block provides sufficient data per condition

**Expected Findings:**
- Group 1 (ABA): May show retention/learning in A₂
- Group 2 (AAB): Should show clear improvement in B vs A₂
- Difference between groups indicates true feedback benefit

### 11.6 Extended Rest Periods

**Decision:** 1.5-2 minutes rest between blocks (increased from 60 seconds)

**Rationale:**
- **Fatigue Management**: Longer rest reduces cumulative fatigue effects
- **Practice Effect Control**: Adequate recovery between conditions
- **Performance Stability**: Ensures participants start each block in similar physical state

### 11.7 Comprehensive Warmup Protocol

**Decision:** 15-minute warmup with extensive practice

**Rationale:**
- **Critical for Validity**: Participants must understand feedback to use it effectively
- **Safety**: Builds confidence for jumping technique onto foam pad
- **Skill Development**: Allows learning of feedback interpretation
- **Anxiety Reduction**: Practice reduces stress and fear
- **Performance Stability**: Minimizes learning effects during data collection

**Evidence:** Without proper warmup, participants cannot effectively use feedback during high-demand motor tasks like landing.

### 11.8 Video Documentation

**Decision:** Continuous video recording with foot touch documentation

**Rationale:**
- **Objective Measure**: Video provides ground truth for foot touches
- **Post-hoc Analysis**: Allows detailed review of stabilization attempts
- **Quality Control**: Verifies proper execution and detects anomalies
- **Safety Documentation**: Records any near-falls or safety events

## 12. Participant Instructions

### 12.1 Pre-Study Instructions (Email/Handout)

**What to Expect:**
- 50-minute session including warmup
- Single-leg jump exercises onto foam pad with eyes open and hands crossed
- Real-time audio feedback from head-mounted device
- Observer will be present for safety
- Video recording for analysis

**What to Bring/Wear:**
- Comfortable athletic clothing
- Athletic shoes with good support
- Remove dangling jewelry
- Tie back long hair

**What to Avoid Before Session:**
- Strenuous exercise 24 hours prior
- Alcohol 24 hours prior
- Heavy meals 2 hours prior

### 12.2 Session Instructions (Verbal)

**During Warmup:**
- "Take your time to understand the audio feedback"
- "The goal is to keep the audio quiet - that means you're stable"
- "Practice jumping onto the foam pad with hands crossed"
- "Ask questions anytime during warmup"

**During Data Collection:**
- "Keep your eyes open throughout"
- "Keep your hands crossed over your chest"
- "Start on hard ground, jump onto the foam pad"
- "Jump when ready after the tone"
- "Try to land and balance on one leg on the pad"
- "The observer is here if you need assistance"
- "If you need to touch your other foot down, that's okay - we're recording it"

**During Rest Periods:**
- "Take the full 1.5-2 minutes to rest"
- "Let me know if you need more time"
- "Stay hydrated"

## 13. Appendices

### Appendix A: Leg Alternation Pattern

**For 8 jumps per block:**
1. Jump 1: Preferred leg (usually right)
2. Jump 2: Non-preferred leg (usually left)
3. Jump 3: Preferred leg
4. Jump 4: Non-preferred leg
5. Jump 5: Preferred leg
6. Jump 6: Non-preferred leg
7. Jump 7: Preferred leg
8. Jump 8: Non-preferred leg

**Rationale:** Equal representation of both legs (4 per leg), prevents fatigue accumulation in single leg.

### Appendix B: Surface Specifications

**Airrex Balance Pad:**
- Standard balance foam pad
- Approximate dimensions: 50 × 41 × 6 cm
- Placed on laboratory hard ground
- Positioned 30-50cm from starting position
- Consistent placement across all participants

**Hard Ground:**
- Laboratory floor or similar firm surface
- Level and stable
- Non-slip but not excessively grippy
- Clear 2m radius landing area

### Appendix C: Device Configuration Parameters

**IMU Configuration:**
- Sampling Rate: 3840Hz
- Sensor Fusion Rate: 4kHz
- Data Recording Rate: 70Hz
- Audio Feedback Rate: Real-time (4kHz)
- Calibration: Motion-based dual-IMU on hard ground (not on foam pad)

**Audio Feedback:**
- Latency: <10ms
- Frequency Range: 200-800Hz
- Stereo Balance: Roll-dependent
- Deadzone: Adaptive (4° initial)

**Jump Detection:**
- Push-off: 1.9g
- Airborne: 0.7g
- Landing: 1.5g
- Min Flight: 300ms

### Appendix D: Data File Structure

**Orientation Data:**
- Filename: `session_<id>_orientation.csv`
- Format: `timestamp,pitch,roll,yaw`
- Sample Rate: 70Hz
- Duration: 10 seconds per jump (700 samples)

**Deadzone Data:**
- Filename: `session_<id>_deadzone.csv`
- Format: `timestamp,pitch_threshold,roll_threshold,yaw_threshold`
- Sample Rate: 10Hz
- Duration: 10 seconds per jump (feedback conditions only)

**Home Position Data:**
- Filename: `session_<id>_home.csv`
- Format: `timestamp,base_pitch,base_roll,base_yaw,move_pitch,move_roll,move_yaw`
- Sample Rate: 10Hz
- Duration: 10 seconds per jump

**Video Recording:**
- Filename: `session_<id>_video.mp4`
- Format: H.264 video codec
- Frame Rate: 30fps minimum
- View: 45-degree side/rear view capturing full body, starting position, and pad

**Foot Touch Log:**
- Filename: `session_<id>_foot_touches.csv`
- Format: `jump_number,timestamp,touch_count,notes`
- Created post-session via video analysis

### Appendix E: Troubleshooting Guide

**Common Issues During Study:**

| Symptom | Likely Cause | Solution |
|---------|--------------|----------|
| No jump detection | Insufficient force | Encourage more forceful push-off |
| Premature detection | Pre-jump movement | Ensure stillness before jump |
| Audio delay/glitches | BLE interference | Check BLE environment, reset device |
| Excessive foot touches | Difficulty too high | Provide additional warmup/practice |
| Participant anxiety | Foam pad concern | Extra reassurance, observer proximity |
| Video recording issues | Storage/battery | Check device before session |
| Pad movement | Not secured | Reposition and secure pad |

### Appendix F: Data Analysis Checklist

**Per Session:**
- [ ] 24 valid jumps recorded (3 blocks × 8 jumps)
- [ ] Video recording complete and clear
- [ ] Foot touch log completed
- [ ] Questionnaire responses collected
- [ ] Data files backed up
- [ ] Participant ID anonymized in all files

**Quality Checks:**
- [ ] All jumps have complete 10-second stabilization data
- [ ] Mode transitions properly logged
- [ ] Video synchronized with device timestamps
- [ ] No missing or corrupted data files
- [ ] Questionnaire complete (no missing responses)
- [ ] Home position calibrated on hard ground before first block

## Document Revision History

- **Version 2.0.0** (2025-11-11): Major protocol update
  - Changed surface from hard ground to Airrex balance pad
  - Changed eyes condition from closed to open
  - Changed hands position from free to crossed over chest
  - Updated jump mechanics: from hard ground onto pad (30-50cm distance)
  - Increased jumps per block from 6 to 8 (24 total)
  - Extended rest periods from 60s to 1.5-2 minutes
  - Reduced stabilization window from 15s to 10s
  - Updated total duration from 45min to 50min
  - Revised safety protocols for new conditions
  - Updated all instructions and rationale

- **Version 1.0.0** (2025-11-03): Initial pilot protocol specification
