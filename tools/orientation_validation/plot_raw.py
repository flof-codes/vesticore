#!/usr/bin/env python3
"""
Simple script to plot raw orientation data with baseline correction.
Uses first 10 seconds to calculate pitch offset for each source.
"""

import sys
import pandas as pd
import matplotlib.pyplot as plt

if len(sys.argv) < 2:
    print("Usage: python plot_raw.py <csv_file>")
    sys.exit(1)

df = pd.read_csv(sys.argv[1])
print(f"Loaded {len(df)} samples")
print(f"Sources: {df['source'].unique()}")

# Calculate pitch offset from first 10 seconds for each source
cal_period = df[df['pc_time_s'] <= 10]
pitch_offsets = {}

print("\nPitch offsets (from first 10s):")
for source in df['source'].unique():
    source_cal = cal_period[cal_period['source'] == source]
    if not source_cal.empty:
        offset = source_cal['pitch'].mean()
        pitch_offsets[source] = offset
        print(f"  {source}: {offset:.2f}°")

# Apply offset correction to pitch
df = df.copy()
for source, offset in pitch_offsets.items():
    mask = df['source'] == source
    df.loc[mask, 'pitch'] = df.loc[mask, 'pitch'] - offset

fig, axes = plt.subplots(3, 1, figsize=(14, 9), sharex=True)

source_styles = {
    'V': {'color': '#2563eb', 'label': 'VestiCore (V)', 'linewidth': 1.5},
    'B': {'color': '#ea580c', 'label': 'BNO086 (B)', 'linewidth': 1.5},
    'L': {'color': '#16a34a', 'label': 'Left IMU (L)', 'linewidth': 1.0},
    'R': {'color': '#dc2626', 'label': 'Right IMU (R)', 'linewidth': 1.0},
}

for source in ['L', 'R', 'V', 'B']:
    if source not in df['source'].unique():
        continue
    data = df[df['source'] == source]
    style = source_styles.get(source, {'color': 'gray', 'label': source, 'linewidth': 1.0})

    axes[0].plot(data['pc_time_s'], data['pitch'], **style)
    axes[1].plot(data['pc_time_s'], data['roll'], **style)
    axes[2].plot(data['pc_time_s'], data['yaw'], **style)

axes[0].set_ylabel('Pitch (°)')
axes[0].legend(loc='upper right')
axes[0].grid(True, alpha=0.3)
axes[0].set_title('Pitch baseline-corrected (offset from first 10s)')

axes[1].set_ylabel('Roll (°)')
axes[1].legend(loc='upper right')
axes[1].grid(True, alpha=0.3)

axes[2].set_ylabel('Yaw (°)')
axes[2].set_xlabel('Time (s)')
axes[2].legend(loc='upper right')
axes[2].grid(True, alpha=0.3)

plt.tight_layout()
plt.show()
