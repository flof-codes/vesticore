# MAX98357A Amplifier Documentation - Final Summary

## System Configuration

- **Supply:** LiPo Battery (4.2V → 3.0V)
- **Speaker:** Adafruit Bone Conductor - 8Ω, 1W rated (2W max)
- **Input:** ESP32 via I²S
- **Amplifier:** MAX98357A in BTL configuration
- **Selected Gain:** **6dB**

## 1. Core Specifications

### 1.1 Output Formula (from Datasheet)

```
Output (dBV) = Input (dBFS) + 2.1dB + Gain (dB)
```

Where: 0dBFS referenced to 0dBV = 1V RMS

### 1.2 Power Specifications (8Ω, 1% THD+N)

| VDD  | Power @ 1% THD+N | Derived from                                 |
| ---- | ---------------- | -------------------------------------------- |
| 5.0V | 1.40W            | Datasheet table                              |
| 4.2V | 1.00W            | from "Output Power vs Load Resistance" Graph |
| 3.7V | 0.77W            | Datasheet table                              |
| 3.0V | 0.50W            | VDD^2 - scaled from 3.7V (no direct curve)   |

## 2. Voltage Requirements at Different Gains

### 2.1 Required Output Voltages (at 0dBFS)

**Formula:** V_RMS = 10^(dBV/20), V_peak = V_RMS × √2

| Gain    | Output (dBV) | V_RMS     | V_peak    |
| ------- | ------------ | --------- | --------- |
| 3dB     | 5.1          | 1.80V     | 2.54V     |
| **6dB** | **8.1**      | **2.54V** | **3.59V** |
| 9dB     | 11.1         | 3.59V     | 5.08V     |

### 2.2 Available Clean Output (from Datasheet Power)

**Formula:** V_RMS = √(P × R), V_peak = V_RMS × √2

| VDD  | P_max @ 1% | V_RMS_max | V_peak_max |
| ---- | ---------- | --------- | ---------- |
| 5.0V | 1.40W      | 3.35V     | 4.74V      |
| 4.2V | 1.00W      | 2.83V     | 4.00V      |
| 3.7V | 0.77W      | 2.48V     | 3.51V      |
| 3.0V | 0.50W      | 2.00V     | 2.83V      |

## 3. Clipping Analysis

### 3.1 Digital Limiting Required

**Formula:** Limiter = min(100%, V_peak_available/V_peak_required × 100%)

| VDD  | 3dB (2.54V) | 6dB (3.59V) | 9dB (5.08V) |
| ---- | ----------- | ----------- | ----------- |
| 4.2V | 100%        | 100%        | 79%         |
| 3.7V | 100%        | 98%         | 69%         |
| 3.0V | 100%        | 79%         | 56%         |

### 3.2 Clean Power Output with Limiting (Sine Wave)

**Formula:** P = (V_RMS × Limiter)² / R

| Gain    | 4.2V      | 3.7V      | 3.0V      |
| ------- | --------- | --------- | --------- |
| 3dB     | 0.41W     | 0.41W     | 0.41W     |
| **6dB** | **0.81W** | **0.77W** | **0.50W** |
| 9dB     | 1.00W     | 0.77W     | 0.50W     |

## 4. Square Wave Analysis

### 4.1 Power Comparison

**Formulas:**

- Sine: P = V²_peak/(2×R)
- Square: P = V²_peak/R

### 4.2 Square Wave Power Output (No Limiting)

| Gain | V_peak | Power (Square) | Power (Sine) |
| ---- | ------ | -------------- | ------------ |
| 3dB  | 2.54V  | 0.81W          | 0.41W        |
| 6dB  | 3.59V  | 1.61W          | 0.81W        |
| 9dB  | 5.08V  | 3.22W          | 1.61W        |

### 4.3 Actual Square Wave Power (with Clipping)

**Formula:** P = min(V_peak_required, V_peak_available)² / R

| VDD  | V_peak_avail | 3dB   | 6dB           | 9dB           |
| ---- | ------------ | ----- | ------------- | ------------- |
| 4.2V | 4.00V        | 0.81W | 1.61W         | 2.00W (clips) |
| 3.7V | 3.51V        | 0.81W | 1.54W (clips) | 1.54W (clips) |
| 3.0V | 2.83V        | 0.81W | 1.00W (clips) | 1.00W (clips) |

## 5. Design Decision: 6dB Gain

**Optimal balance achieved:**

- **Sine waves:** 0.81W matches speaker's 1W continuous rating
- **No clipping at 4.2V:** Full dynamic range preserved
- **Minimal limiting:** Only 2% at 3.7V, 21% at 3.0V
- **Square wave option:** 1.61W available for brief peaks (< 2W max)
- **Signal integrity:** Avoids heavy digital limiting of 9dB setting

**Conclusion:** 6dB gain maximizes usable power while maintaining clean audio across the battery voltage range.

## 6. SD_MODE Resistor Calculation (Stereo Select)

- **Left channel:** `SD_MODE → 3.3 V` (direct HIGH).
- **Right channel:** `SD_MODE → 3.3 V` **via RSMALL ≈ 210 kΩ (1%)**.

**Formulas (kΩ):**
`RSMALL = 94·VDDIO − 100` → at **3.3 V** → **210.2 kΩ**
