#!/usr/bin/env python3
"""
Orientation Validation Analysis

Analyzes captured orientation data to compute:
- Static noise (standard deviation at rest)
- Drop test metrics (overshoot, settling time)
- Comparison between VestiCore and BNO086 reference

Usage:
    python analyze_orientation.py orientation_data.csv
    python analyze_orientation.py orientation_data.csv --plot
    python analyze_orientation.py orientation_data.csv --cal-flat-end 30 --cal-tilt-end 60
"""

import argparse
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

try:
    import pandas as pd
    import numpy as np
except ImportError:
    print("Error: pandas and numpy required. Run: pip install pandas numpy")
    sys.exit(1)


@dataclass
class CalibrationResult:
    """Result of coordinate frame calibration using rotation offset."""
    # Rotation quaternion to transform B frame to V frame [w, x, y, z]
    rotation_quat: tuple[float, float, float, float]
    # For display purposes
    pitch_offset_deg: float
    roll_offset_deg: float
    yaw_offset_deg: float


def euler_to_quat(pitch: float, roll: float, yaw: float) -> np.ndarray:
    """Convert Euler angles (degrees) to quaternion [w, x, y, z]."""
    # Convert to radians
    pitch_r = np.radians(pitch)
    roll_r = np.radians(roll)
    yaw_r = np.radians(yaw)

    # Compute quaternion (ZYX convention: yaw, pitch, roll)
    cy, sy = np.cos(yaw_r / 2), np.sin(yaw_r / 2)
    cp, sp = np.cos(pitch_r / 2), np.sin(pitch_r / 2)
    cr, sr = np.cos(roll_r / 2), np.sin(roll_r / 2)

    w = cr * cp * cy + sr * sp * sy
    x = sr * cp * cy - cr * sp * sy
    y = cr * sp * cy + sr * cp * sy
    z = cr * cp * sy - sr * sp * cy

    return np.array([w, x, y, z])


def quat_multiply(q1: np.ndarray, q2: np.ndarray) -> np.ndarray:
    """Multiply two quaternions q1 * q2."""
    w1, x1, y1, z1 = q1
    w2, x2, y2, z2 = q2

    return np.array([
        w1*w2 - x1*x2 - y1*y2 - z1*z2,
        w1*x2 + x1*w2 + y1*z2 - z1*y2,
        w1*y2 - x1*z2 + y1*w2 + z1*x2,
        w1*z2 + x1*y2 - y1*x2 + z1*w2
    ])


def quat_conjugate(q: np.ndarray) -> np.ndarray:
    """Quaternion conjugate (inverse for unit quaternions)."""
    return np.array([q[0], -q[1], -q[2], -q[3]])


def quat_to_euler(q: np.ndarray) -> tuple[float, float, float]:
    """Convert quaternion [w, x, y, z] to Euler angles (pitch, roll, yaw) in degrees."""
    w, x, y, z = q

    # Roll (x-axis rotation)
    sinr_cosp = 2 * (w * x + y * z)
    cosr_cosp = 1 - 2 * (x * x + y * y)
    roll = np.arctan2(sinr_cosp, cosr_cosp)

    # Pitch (y-axis rotation)
    sinp = 2 * (w * y - z * x)
    sinp = np.clip(sinp, -1, 1)
    pitch = np.arcsin(sinp)

    # Yaw (z-axis rotation)
    siny_cosp = 2 * (w * z + x * y)
    cosy_cosp = 1 - 2 * (y * y + z * z)
    yaw = np.arctan2(siny_cosp, cosy_cosp)

    return np.degrees(pitch), np.degrees(roll), np.degrees(yaw)


def calibrate_frames(df: pd.DataFrame,
                     flat_start: float, flat_end: float,
                     tilt_start: float = None, tilt_end: float = None) -> CalibrationResult:
    """
    Calibrate BNO086 frame to VestiCore frame using rotation offset.

    Computes the rotation quaternion R such that: V = R * B
    This properly handles 3D rotational misalignment between sensor frames.

    Args:
        df: DataFrame with orientation data
        flat_start, flat_end: Time range for calibration reference position
        tilt_start, tilt_end: Optional - used for validation only

    Returns:
        CalibrationResult with rotation quaternion
    """
    # Get data for calibration period
    flat_mask = (df['pc_time_s'] >= flat_start) & (df['pc_time_s'] <= flat_end)
    flat_data = df[flat_mask]

    # Compute mean orientation for each source
    def get_mean(data: pd.DataFrame, source: str):
        s = data[data['source'] == source]
        if s.empty:
            return None
        return {
            'pitch': s['pitch'].mean(),
            'roll': s['roll'].mean(),
            'yaw': s['yaw'].mean()
        }

    v_flat = get_mean(flat_data, 'V')
    b_flat = get_mean(flat_data, 'B')

    if not all([v_flat, b_flat]):
        print("Warning: Missing data for calibration, using identity transform")
        return CalibrationResult(
            rotation_quat=(1.0, 0.0, 0.0, 0.0),
            pitch_offset_deg=0, roll_offset_deg=0, yaw_offset_deg=0
        )

    # Convert to quaternions
    q_v = euler_to_quat(v_flat['pitch'], v_flat['roll'], v_flat['yaw'])
    q_b = euler_to_quat(b_flat['pitch'], b_flat['roll'], b_flat['yaw'])

    # Compute rotation offset: R = V * B^(-1)
    # This gives us the rotation that transforms B frame to V frame
    q_offset = quat_multiply(q_v, quat_conjugate(q_b))

    # Normalize quaternion
    q_offset = q_offset / np.linalg.norm(q_offset)

    # Convert offset to Euler for display
    offset_pitch, offset_roll, offset_yaw = quat_to_euler(q_offset)

    result = CalibrationResult(
        rotation_quat=tuple(q_offset),
        pitch_offset_deg=offset_pitch,
        roll_offset_deg=offset_roll,
        yaw_offset_deg=offset_yaw
    )

    print("\n" + "=" * 60)
    print("CALIBRATION RESULTS (Rotation Offset)")
    print("=" * 60)
    print(f"Reference position (V): pitch={v_flat['pitch']:.2f}°, roll={v_flat['roll']:.2f}°, yaw={v_flat['yaw']:.2f}°")
    print(f"Reference position (B): pitch={b_flat['pitch']:.2f}°, roll={b_flat['roll']:.2f}°, yaw={b_flat['yaw']:.2f}°")
    print("-" * 60)
    print(f"Rotation offset: pitch={offset_pitch:.2f}°, roll={offset_roll:.2f}°, yaw={offset_yaw:.2f}°")
    print(f"Quaternion [w,x,y,z]: [{q_offset[0]:.4f}, {q_offset[1]:.4f}, {q_offset[2]:.4f}, {q_offset[3]:.4f}]")

    # Validation against tilt position if provided
    if tilt_start is not None and tilt_end is not None:
        tilt_mask = (df['pc_time_s'] >= tilt_start) & (df['pc_time_s'] <= tilt_end)
        tilt_data = df[tilt_mask]
        v_tilt = get_mean(tilt_data, 'V')
        b_tilt = get_mean(tilt_data, 'B')

        if v_tilt and b_tilt:
            # Apply calibration to B tilt and compare with V tilt
            q_b_tilt = euler_to_quat(b_tilt['pitch'], b_tilt['roll'], b_tilt['yaw'])
            q_b_corrected = quat_multiply(q_offset, q_b_tilt)
            corrected_pitch, corrected_roll, corrected_yaw = quat_to_euler(q_b_corrected)

            print("-" * 60)
            print("Validation at tilt position:")
            print(f"  V measured:    pitch={v_tilt['pitch']:.2f}°, roll={v_tilt['roll']:.2f}°")
            print(f"  B corrected:   pitch={corrected_pitch:.2f}°, roll={corrected_roll:.2f}°")
            print(f"  Error:         pitch={abs(v_tilt['pitch'] - corrected_pitch):.2f}°, roll={abs(v_tilt['roll'] - corrected_roll):.2f}°")

    return result


def apply_calibration(df: pd.DataFrame, cal: CalibrationResult) -> pd.DataFrame:
    """Apply calibration rotation to transform B data into V coordinate frame."""
    df = df.copy()

    b_mask = df['source'] == 'B'
    q_offset = np.array(cal.rotation_quat)

    # Apply rotation to each B sample
    for idx in df[b_mask].index:
        pitch = df.loc[idx, 'pitch']
        roll = df.loc[idx, 'roll']
        yaw = df.loc[idx, 'yaw']

        # Convert to quaternion, apply rotation, convert back
        q_b = euler_to_quat(pitch, roll, yaw)
        q_corrected = quat_multiply(q_offset, q_b)
        new_pitch, new_roll, new_yaw = quat_to_euler(q_corrected)

        df.loc[idx, 'pitch'] = new_pitch
        df.loc[idx, 'roll'] = new_roll
        df.loc[idx, 'yaw'] = new_yaw

    return df


@dataclass
class StaticNoiseMetrics:
    """Metrics from static noise test."""
    source: str
    pitch_sd: float
    roll_sd: float
    yaw_sd: float
    sample_count: int


@dataclass
class DropTestMetrics:
    """Metrics from drop test."""
    source: str
    overshoot_deg: float  # Max deviation past target
    settling_time_s: float  # Time to reach ±0.5° of final
    final_offset_deg: float  # Final value offset from 0


def load_data(csv_file: str) -> pd.DataFrame:
    """Load orientation data from CSV."""
    df = pd.read_csv(csv_file)
    print(f"Loaded {len(df)} samples from {csv_file}")
    print(f"Sources: {df['source'].unique()}")
    print(f"Time range: {df['pc_time_s'].min():.3f}s to {df['pc_time_s'].max():.3f}s")
    return df


def apply_sign_corrections(df: pd.DataFrame, cal_end: float = 10.0) -> pd.DataFrame:
    """
    Apply sign corrections and baseline offset to align all sources.

    Sign corrections:
    1. Invert V, B pitch (L, R pitch unchanged)
    2. Invert V, L, R roll
    3. Apply baseline offset correction using the calibration period
    """
    df = df.copy()

    # Invert pitch for all sources
    df['pitch'] = df['pitch'] * -1

    # L and R pitch need additional inversion
    lr_mask = df['source'].isin(['L', 'R'])
    df.loc[lr_mask, 'pitch'] = df.loc[lr_mask, 'pitch'] * -1

    # V roll needs to be inverted
    v_mask = df['source'] == 'V'
    df.loc[v_mask, 'roll'] = df.loc[v_mask, 'roll'] * -1

    # L and R roll need to be inverted
    lr_mask = df['source'].isin(['L', 'R'])
    df.loc[lr_mask, 'roll'] = df.loc[lr_mask, 'roll'] * -1

    # Apply baseline offset correction from calibration period
    cal_period = df[df['pc_time_s'] <= cal_end]

    for source in df['source'].unique():
        source_cal = cal_period[cal_period['source'] == source]
        if source_cal.empty:
            continue

        mask = df['source'] == source
        for axis in ['pitch', 'roll', 'yaw']:
            offset = source_cal[axis].mean()
            df.loc[mask, axis] = df.loc[mask, axis] - offset

    return df


def analyze_static_noise(df: pd.DataFrame, start_s: float = 0, end_s: Optional[float] = None) -> list[StaticNoiseMetrics]:
    """
    Analyze static noise from a period where the device was stationary.

    Args:
        df: DataFrame with orientation data
        start_s: Start time in seconds
        end_s: End time in seconds (None = end of data)
    """
    if end_s is None:
        end_s = df['pc_time_s'].max()

    mask = (df['pc_time_s'] >= start_s) & (df['pc_time_s'] <= end_s)
    subset = df[mask]

    results = []
    for source in subset['source'].unique():
        source_data = subset[subset['source'] == source]

        metrics = StaticNoiseMetrics(
            source=source,
            pitch_sd=source_data['pitch'].std(),
            roll_sd=source_data['roll'].std(),
            yaw_sd=source_data['yaw'].std(),
            sample_count=len(source_data)
        )
        results.append(metrics)

    return results


def find_drop_events(df: pd.DataFrame, axis: str = 'pitch',
                     min_drop_deg: float = 15.0, min_gap_s: float = 3.0) -> list[tuple[float, float]]:
    """
    Find drop events by detecting rapid transitions.

    Args:
        df: DataFrame with orientation data
        axis: Which axis to analyze
        min_drop_deg: Minimum angle change to count as a drop
        min_gap_s: Minimum time between drops (debounce)

    Returns list of (start_time, end_time) tuples for each drop.
    """
    # Use combined/averaged data for event detection
    v_data = df[df['source'] == 'V'].copy()
    if v_data.empty:
        print("Warning: No 'V' source data found, using first available source")
        v_data = df[df['source'] == df['source'].iloc[0]].copy()

    v_data = v_data.sort_values('pc_time_s').reset_index(drop=True)

    # Smooth the data slightly to reduce noise (rolling mean over 10 samples)
    v_data['smooth'] = v_data[axis].rolling(window=10, center=True).mean()
    v_data['smooth'] = v_data['smooth'].fillna(v_data[axis])

    # Compute rate of change on smoothed data
    v_data['d_angle'] = v_data['smooth'].diff() / v_data['pc_time_s'].diff()

    # Find rapid transitions (either direction)
    rate_threshold = 100  # degrees per second (fast movement)
    drops = []
    last_drop_end = -min_gap_s  # Allow first drop immediately

    i = 0
    while i < len(v_data):
        row = v_data.iloc[i]

        # Check for rapid movement start
        if abs(row['d_angle']) > rate_threshold:
            drop_start_time = row['pc_time_s']
            start_angle = row['smooth']

            # Find end of rapid movement
            j = i + 1
            while j < len(v_data) and abs(v_data.iloc[j]['d_angle']) > 20:
                j += 1

            if j < len(v_data):
                end_angle = v_data.iloc[j]['smooth']
                drop_end_time = v_data.iloc[j]['pc_time_s']

                # Check if this is a significant drop
                angle_change = abs(end_angle - start_angle)
                if angle_change >= min_drop_deg and (drop_start_time - last_drop_end) >= min_gap_s:
                    drops.append((drop_start_time - 0.5, drop_end_time + 2.0))
                    last_drop_end = drop_end_time + 2.0

                i = j
            else:
                i += 1
        else:
            i += 1

    print(f"Found {len(drops)} drop events (min {min_drop_deg}° change, {min_gap_s}s gap)")
    return drops


def analyze_drop_test(df: pd.DataFrame, drop_start: float, drop_end: float,
                      axis: str = 'pitch', target_deg: float = 0.0) -> list[DropTestMetrics]:
    """
    Analyze a single drop test event.

    Args:
        df: Full DataFrame
        drop_start: Start time of analysis window
        drop_end: End time of analysis window
        axis: Which axis to analyze ('pitch' or 'roll')
        target_deg: Target angle after drop (usually 0)
    """
    mask = (df['pc_time_s'] >= drop_start) & (df['pc_time_s'] <= drop_end)
    subset = df[mask]

    results = []
    for source in subset['source'].unique():
        source_data = subset[subset['source'] == source].copy()
        source_data = source_data.sort_values('pc_time_s').reset_index(drop=True)

        if len(source_data) < 10:
            continue

        angle = source_data[axis].values
        time = source_data['pc_time_s'].values

        # Find the drop transition (largest negative derivative)
        d_angle = np.diff(angle)
        drop_idx = np.argmin(d_angle)

        # Overshoot: minimum value past target after drop
        post_drop = angle[drop_idx:]
        overshoot = abs(min(post_drop) - target_deg) if len(post_drop) > 0 else 0

        # Final value (average of last 20% of samples)
        final_samples = angle[int(len(angle) * 0.8):]
        final_value = np.mean(final_samples)
        final_offset = final_value - target_deg

        # Settling time: time to reach within ±0.5° of final value
        settling_threshold = 0.5
        settling_time = 0
        for i in range(drop_idx, len(angle)):
            if abs(angle[i] - final_value) <= settling_threshold:
                # Check if it stays within threshold
                remaining = angle[i:]
                if all(abs(remaining - final_value) <= settling_threshold * 2):
                    settling_time = time[i] - time[drop_idx]
                    break

        metrics = DropTestMetrics(
            source=source,
            overshoot_deg=overshoot,
            settling_time_s=settling_time,
            final_offset_deg=final_offset
        )
        results.append(metrics)

    return results


def print_static_noise_report(metrics: list[StaticNoiseMetrics]):
    """Print formatted static noise report."""
    print("\n" + "=" * 60)
    print("STATIC NOISE ANALYSIS")
    print("=" * 60)
    print(f"{'Source':<8} {'Pitch SD':<12} {'Roll SD':<12} {'Yaw SD':<12} {'Samples':<10}")
    print("-" * 60)

    for m in sorted(metrics, key=lambda x: x.source):
        print(f"{m.source:<8} {m.pitch_sd:<12.4f} {m.roll_sd:<12.4f} {m.yaw_sd:<12.4f} {m.sample_count:<10}")

    # Compute dual-IMU benefit
    v_metrics = next((m for m in metrics if m.source == 'V'), None)
    l_metrics = next((m for m in metrics if m.source == 'L'), None)
    r_metrics = next((m for m in metrics if m.source == 'R'), None)

    if v_metrics and l_metrics and r_metrics:
        print("\n" + "-" * 60)
        print("DUAL-IMU NOISE REDUCTION:")
        avg_single = (l_metrics.pitch_sd + r_metrics.pitch_sd) / 2
        reduction = (1 - v_metrics.pitch_sd / avg_single) * 100 if avg_single > 0 else 0
        print(f"  Pitch: {reduction:.1f}% reduction (avg single: {avg_single:.4f}°, dual: {v_metrics.pitch_sd:.4f}°)")

        avg_single = (l_metrics.roll_sd + r_metrics.roll_sd) / 2
        reduction = (1 - v_metrics.roll_sd / avg_single) * 100 if avg_single > 0 else 0
        print(f"  Roll:  {reduction:.1f}% reduction (avg single: {avg_single:.4f}°, dual: {v_metrics.roll_sd:.4f}°)")


def analyze_yaw_drift(df: pd.DataFrame, periods: list[tuple[float, float]]) -> None:
    """
    Analyze yaw drift over specified time periods.

    Args:
        df: DataFrame with orientation data
        periods: List of (start_s, end_s) tuples for each period to analyze
    """
    print("\n" + "=" * 60)
    print("YAW DRIFT ANALYSIS")
    print("=" * 60)

    for start_s, end_s in periods:
        duration = end_s - start_s
        print(f"\nPeriod: {start_s:.0f}s - {end_s:.0f}s ({duration:.0f}s)")
        print("-" * 60)
        print(f"{'Source':<8} {'Start':<12} {'End':<12} {'Drift':<12} {'Rate':<15}")
        print("-" * 60)

        mask = (df['pc_time_s'] >= start_s) & (df['pc_time_s'] <= end_s)
        period_data = df[mask]

        for source in sorted(period_data['source'].unique()):
            source_data = period_data[period_data['source'] == source].sort_values('pc_time_s')

            if len(source_data) < 2:
                continue

            # Get start and end yaw values (average of first/last few samples for stability)
            n_avg = min(10, len(source_data) // 4)
            start_yaw = source_data['yaw'].iloc[:n_avg].mean()
            end_yaw = source_data['yaw'].iloc[-n_avg:].mean()

            drift = end_yaw - start_yaw
            drift_rate = drift / duration * 60  # degrees per minute

            print(f"{source:<8} {start_yaw:<12.2f}° {end_yaw:<12.2f}° {drift:<12.2f}° {drift_rate:<12.2f}°/min")


def analyze_alignment(df: pd.DataFrame, start_s: float, end_s: Optional[float] = None) -> None:
    """
    Analyze alignment between VestiCore and BNO086 over a time period.

    Computes RMS error and standard deviation of difference between V and B.

    Args:
        df: DataFrame with orientation data
        start_s: Start time in seconds
        end_s: End time in seconds (None = end of data)
    """
    if end_s is None:
        end_s = df['pc_time_s'].max()

    mask = (df['pc_time_s'] >= start_s) & (df['pc_time_s'] <= end_s)
    period_data = df[mask]

    v_data = period_data[period_data['source'] == 'V'].sort_values('pc_time_s')
    b_data = period_data[period_data['source'] == 'B'].sort_values('pc_time_s')

    if v_data.empty or b_data.empty:
        print("Warning: Missing V or B data for alignment analysis")
        return

    # Interpolate B to V timestamps for comparison
    v_times = v_data['pc_time_s'].values
    b_times = b_data['pc_time_s'].values

    print("\n" + "=" * 60)
    print(f"ALIGNMENT ANALYSIS (VestiCore vs BNO086)")
    print(f"Period: {start_s:.0f}s - {end_s:.0f}s")
    print("=" * 60)
    print(f"{'Axis':<10} {'RMS Error':<15} {'Mean Error':<15} {'SD of Diff':<15}")
    print("-" * 60)

    for axis in ['pitch', 'roll']:
        # Interpolate B values to V timestamps
        b_interp = np.interp(v_times, b_times, b_data[axis].values)
        v_values = v_data[axis].values

        diff = v_values - b_interp
        rms = np.sqrt(np.mean(diff ** 2))
        mean_err = np.mean(diff)
        sd = np.std(diff)

        print(f"{axis.capitalize():<10} {rms:<15.3f}° {mean_err:<15.3f}° {sd:<15.3f}°")

    print("-" * 60)
    print(f"Samples: V={len(v_data)}, B={len(b_data)}")


def print_drop_test_report(metrics: list[DropTestMetrics], drop_num: int):
    """Print formatted drop test report."""
    print(f"\n{'=' * 60}")
    print(f"DROP TEST #{drop_num}")
    print("=" * 60)
    print(f"{'Source':<8} {'Overshoot':<12} {'Settling':<12} {'Final Offset':<12}")
    print("-" * 60)

    for m in sorted(metrics, key=lambda x: x.source):
        print(f"{m.source:<8} {m.overshoot_deg:<12.2f}° {m.settling_time_s:<12.3f}s {m.final_offset_deg:<12.2f}°")


def plot_drop_tests(df: pd.DataFrame, drops: list[tuple[float, float]], axis: str = 'roll',
                    output_file: Optional[str] = None, show: bool = True):
    """Plot detailed view of each drop test."""
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("Warning: matplotlib not installed, skipping plots")
        return

    if not drops:
        print("No drop tests to plot")
        return

    # Limit to first 6 drops for readability
    drops_to_plot = drops[:6]
    n_drops = len(drops_to_plot)

    cols = min(3, n_drops)
    rows = (n_drops + cols - 1) // cols

    fig, axes = plt.subplots(rows, cols, figsize=(5 * cols, 4 * rows), squeeze=False)

    source_styles = {
        'V': {'color': '#2563eb', 'label': 'VestiCore', 'linewidth': 1.5},
        'B': {'color': '#ea580c', 'label': 'BNO086', 'linewidth': 1.5},
        'L': {'color': '#16a34a', 'label': 'Left IMU', 'linewidth': 0.8},
        'R': {'color': '#dc2626', 'label': 'Right IMU', 'linewidth': 0.8},
    }

    for idx, (start, end) in enumerate(drops_to_plot):
        row, col = idx // cols, idx % cols
        ax = axes[row, col]

        mask = (df['pc_time_s'] >= start) & (df['pc_time_s'] <= end)
        drop_data = df[mask]

        for source in ['L', 'R', 'V', 'B']:
            if source not in drop_data['source'].unique():
                continue
            source_data = drop_data[drop_data['source'] == source]
            style = source_styles[source]

            alpha = 0.9 if source in ['V', 'B'] else 0.6
            ax.plot(source_data['pc_time_s'], source_data[axis],
                   color=style['color'], linewidth=style['linewidth'],
                   label=style['label'], alpha=alpha)

        ax.set_title(f'Drop #{idx + 1} ({start:.1f}s - {end:.1f}s)', fontsize=11)
        ax.set_xlabel('Time (s)')
        ax.set_ylabel(f'{axis.capitalize()} (°)')
        ax.grid(True, alpha=0.3)
        ax.axhline(y=0, color='gray', linestyle='--', alpha=0.5)

        if idx == 0:
            ax.legend(loc='upper right', fontsize=8)

    # Hide unused subplots
    for idx in range(n_drops, rows * cols):
        row, col = idx // cols, idx % cols
        axes[row, col].set_visible(False)

    plt.suptitle(f'Drop Test Details ({axis.capitalize()} axis)', fontsize=12)
    plt.tight_layout()

    if output_file:
        drop_file = output_file.replace('.png', '_drops.png')
        plt.savefig(drop_file, dpi=150)
        print(f"Drop test plot saved to {drop_file}")


def plot_data(df: pd.DataFrame, output_file: Optional[str] = None):
    """Create visualization plots."""
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("Warning: matplotlib not installed, skipping plots")
        return

    fig, axes = plt.subplots(3, 1, figsize=(14, 9), sharex=True)

    # Colors and labels
    source_styles = {
        'V': {'color': '#2563eb', 'label': 'VestiCore', 'linewidth': 1.2, 'alpha': 1.0},
        'B': {'color': '#ea580c', 'label': 'BNO086 Reference', 'linewidth': 1.2, 'alpha': 0.9},
        'L': {'color': '#16a34a', 'label': 'Left IMU', 'linewidth': 0.8, 'alpha': 0.6},
        'R': {'color': '#dc2626', 'label': 'Right IMU', 'linewidth': 0.8, 'alpha': 0.6},
    }

    # Plot order: L, R first (background), then V, B (foreground)
    plot_order = ['L', 'R', 'V', 'B']

    for source in plot_order:
        if source not in df['source'].unique():
            continue
        source_data = df[df['source'] == source]
        style = source_styles.get(source, {'color': 'gray', 'label': source, 'linewidth': 0.5, 'alpha': 0.5})

        axes[0].plot(source_data['pc_time_s'], source_data['pitch'],
                     color=style['color'], alpha=style['alpha'],
                     label=style['label'], linewidth=style['linewidth'])
        axes[1].plot(source_data['pc_time_s'], source_data['roll'],
                     color=style['color'], alpha=style['alpha'],
                     label=style['label'], linewidth=style['linewidth'])
        axes[2].plot(source_data['pc_time_s'], source_data['yaw'],
                     color=style['color'], alpha=style['alpha'],
                     label=style['label'], linewidth=style['linewidth'])

    axes[0].set_ylabel('Pitch (°)')
    axes[0].legend(loc='upper right', fontsize=9)
    axes[0].grid(True, alpha=0.3)

    axes[1].set_ylabel('Roll (°)')
    axes[1].legend(loc='upper right', fontsize=9)
    axes[1].grid(True, alpha=0.3)

    axes[2].set_ylabel('Yaw (°)')
    axes[2].set_xlabel('Time (s)')
    axes[2].legend(loc='upper right', fontsize=9)
    axes[2].grid(True, alpha=0.3)

    plt.suptitle('Orientation Validation: VestiCore vs BNO086 Reference', fontsize=12)
    plt.tight_layout()

    if output_file:
        plt.savefig(output_file, dpi=150)
        print(f"Plot saved to {output_file}")


def plot_pitch_roll_from_time(df: pd.DataFrame, start_s: float = 73.0, output_file: Optional[str] = None):
    """Plot Pitch and Roll from a specific time until end."""
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("Warning: matplotlib not installed, skipping plots")
        return

    # Filter data from start_s to end
    mask = df['pc_time_s'] >= start_s
    subset = df[mask]

    if subset.empty:
        print(f"No data after {start_s}s")
        return

    fig, axes = plt.subplots(2, 1, figsize=(14, 8), sharex=True)

    source_styles = {
        'V': {'color': '#2563eb', 'label': 'VestiCore', 'linewidth': 1.2, 'alpha': 1.0},
        'B': {'color': '#ea580c', 'label': 'BNO086 Reference', 'linewidth': 1.2, 'alpha': 0.9},
        'L': {'color': '#16a34a', 'label': 'Left IMU', 'linewidth': 0.8, 'alpha': 0.6},
        'R': {'color': '#dc2626', 'label': 'Right IMU', 'linewidth': 0.8, 'alpha': 0.6},
    }

    plot_order = ['L', 'R', 'V', 'B']

    for source in plot_order:
        if source not in subset['source'].unique():
            continue
        source_data = subset[subset['source'] == source]
        style = source_styles.get(source, {'color': 'gray', 'label': source, 'linewidth': 0.5, 'alpha': 0.5})

        axes[0].plot(source_data['pc_time_s'], source_data['pitch'],
                     color=style['color'], alpha=style['alpha'],
                     label=style['label'], linewidth=style['linewidth'])
        axes[1].plot(source_data['pc_time_s'], source_data['roll'],
                     color=style['color'], alpha=style['alpha'],
                     label=style['label'], linewidth=style['linewidth'])

    axes[0].set_ylabel('Pitch (°)')
    axes[0].legend(loc='upper right', fontsize=9)
    axes[0].grid(True, alpha=0.3)

    axes[1].set_ylabel('Roll (°)')
    axes[1].set_xlabel('Time (s)')
    axes[1].legend(loc='upper right', fontsize=9)
    axes[1].grid(True, alpha=0.3)

    end_s = subset['pc_time_s'].max()
    plt.suptitle(f'Pitch and Roll ({start_s:.0f}s - {end_s:.0f}s)', fontsize=12)
    plt.tight_layout()

    if output_file:
        suffix_file = output_file.replace('.png', f'_from_{int(start_s)}s.png')
        plt.savefig(suffix_file, dpi=150)
        print(f"Pitch/Roll plot saved to {suffix_file}")


def main():
    parser = argparse.ArgumentParser(
        description="Analyze orientation validation data",
        formatter_class=argparse.RawDescriptionHelpFormatter
    )

    parser.add_argument('csv_file', type=str, help='Input CSV file from dual_serial_reader.py')
    parser.add_argument('--plot', action='store_true', help='Show plots')
    parser.add_argument('--save-plot', type=str, help='Save plot to file')
    parser.add_argument('--static-start', type=float, default=0,
                        help='Start time for static analysis (seconds)')
    parser.add_argument('--static-end', type=float, default=None,
                        help='End time for static analysis (seconds)')
    parser.add_argument('--axis', type=str, default='roll',
                        choices=['pitch', 'roll'], help='Axis for drop test analysis')

    # Calibration arguments
    parser.add_argument('--cal-flat-start', type=float, default=0,
                        help='Start time for reference calibration period')
    parser.add_argument('--cal-flat-end', type=float, default=None,
                        help='End time for reference calibration (enables calibration)')
    parser.add_argument('--cal-tilt-start', type=float, default=None,
                        help='Start time for validation position (optional)')
    parser.add_argument('--cal-tilt-end', type=float, default=None,
                        help='End time for validation position (optional, shows calibration error)')

    args = parser.parse_args()

    if not Path(args.csv_file).exists():
        print(f"Error: File not found: {args.csv_file}")
        sys.exit(1)

    # Load data
    df = load_data(args.csv_file)

    # Apply sign corrections to align coordinate frames
    df = apply_sign_corrections(df)

    # Apply calibration if specified
    if args.cal_flat_end is not None:
        # Tilt positions are optional - used for validation only
        cal_tilt_start = args.cal_tilt_start if args.cal_tilt_start else args.cal_flat_end
        cal_tilt_end = args.cal_tilt_end  # May be None

        cal = calibrate_frames(
            df,
            flat_start=args.cal_flat_start,
            flat_end=args.cal_flat_end,
            tilt_start=cal_tilt_start if cal_tilt_end else None,
            tilt_end=cal_tilt_end
        )
        df = apply_calibration(df, cal)
        print("Calibration applied to BNO086 data")

    # Static noise analysis
    if args.static_end:
        static_metrics = analyze_static_noise(df, args.static_start, args.static_end)
        print_static_noise_report(static_metrics)
    else:
        # Use first 10 seconds by default if no range specified
        static_metrics = analyze_static_noise(df, 0, min(10, df['pc_time_s'].max()))
        print_static_noise_report(static_metrics)

    # Yaw drift analysis using calibration periods if specified
    drift_periods = []
    if args.cal_flat_end is not None:
        drift_periods.append((args.cal_flat_start, args.cal_flat_end))
    if args.cal_tilt_start is not None and args.cal_tilt_end is not None:
        drift_periods.append((args.cal_tilt_start, args.cal_tilt_end))
    if drift_periods:
        analyze_yaw_drift(df, drift_periods)

    # Alignment analysis (from end of tilt calibration to end of data)
    if args.cal_tilt_end is not None:
        analyze_alignment(df, start_s=args.cal_tilt_end)

    # Drop test analysis
    drops = find_drop_events(df, axis=args.axis)
    for i, (start, end) in enumerate(drops):
        drop_metrics = analyze_drop_test(df, start, end, axis=args.axis)
        print_drop_test_report(drop_metrics, i + 1)

    # Plotting
    if args.plot or args.save_plot:
        import matplotlib.pyplot as plt

        plot_data(df, args.save_plot)
        if drops:
            plot_drop_tests(df, drops, axis=args.axis, output_file=args.save_plot)
        plot_pitch_roll_from_time(df, start_s=73.0, output_file=args.save_plot)

        # Show all plots at once
        if args.plot:
            plt.show()


if __name__ == '__main__':
    main()
