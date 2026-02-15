#!/usr/bin/env python3
"""Analyze discharge curve from battery test data."""

import csv
from pathlib import Path

def load_discharge_data():
    """Load and combine discharge runs."""
    base = Path(__file__).parent / "full_discharge"

    data = []
    cumulative_time = 0

    # Run 1
    with open(base / "discharge_20251220_203014.csv") as f:
        reader = csv.DictReader(f)
        for row in reader:
            data.append({
                'time': cumulative_time + int(row['elapsed_sec']),
                'voltage': float(row['voltage'])
            })
        cumulative_time = data[-1]['time']

    # Run 2 (add small gap for reconnection)
    cumulative_time += 27  # ~27 second gap between runs
    with open(base / "discharge_20251220_210107.csv") as f:
        reader = csv.DictReader(f)
        for row in reader:
            data.append({
                'time': cumulative_time + int(row['elapsed_sec']),
                'voltage': float(row['voltage'])
            })

    return data

def moving_average(data, window=10):
    """Apply moving average to smooth voltage readings."""
    smoothed = []
    for i in range(len(data)):
        start = max(0, i - window // 2)
        end = min(len(data), i + window // 2 + 1)
        avg_voltage = sum(d['voltage'] for d in data[start:end]) / (end - start)
        smoothed.append({
            'time': data[i]['time'],
            'voltage': avg_voltage
        })
    return smoothed

def analyze_curve(data):
    """Analyze the discharge curve."""
    total_time = data[-1]['time']

    print("=" * 60)
    print("LiPo Discharge Curve Analysis")
    print("=" * 60)
    print(f"Total discharge time: {total_time} seconds ({total_time/60:.1f} min)")
    print(f"Voltage range: {data[0]['voltage']:.3f}V -> {data[-1]['voltage']:.3f}V")
    print()

    # Calculate capacity consumed at each point (assuming constant current)
    # time/total_time = capacity_consumed/total_capacity
    print("Voltage vs Capacity Consumed (assuming constant current):")
    print("-" * 60)
    print(f"{'Capacity %':>12} {'Voltage':>10} {'Time (s)':>10} {'mV/% capacity':>15}")
    print("-" * 60)

    # Sample at 10% intervals
    last_voltage = data[0]['voltage']
    for pct in range(0, 101, 10):
        target_time = (pct / 100) * total_time
        # Find closest data point
        closest = min(data, key=lambda d: abs(d['time'] - target_time))

        if pct > 0:
            mv_per_pct = (last_voltage - closest['voltage']) * 1000 / 10
        else:
            mv_per_pct = 0

        print(f"{pct:>12}% {closest['voltage']:>9.3f}V {closest['time']:>10} {mv_per_pct:>14.1f}")
        last_voltage = closest['voltage']

    print()
    print("Non-linearity Analysis:")
    print("-" * 60)

    # Divide into regions and calculate mV/% for each
    regions = [
        (0, 25, "Start (100-75% remaining)"),
        (25, 50, "Mid-high (75-50% remaining)"),
        (50, 75, "Mid-low (50-25% remaining)"),
        (75, 100, "End (25-0% remaining)")
    ]

    for start_pct, end_pct, name in regions:
        start_time = (start_pct / 100) * total_time
        end_time = (end_pct / 100) * total_time

        start_point = min(data, key=lambda d: abs(d['time'] - start_time))
        end_point = min(data, key=lambda d: abs(d['time'] - end_time))

        voltage_drop = start_point['voltage'] - end_point['voltage']
        mv_per_pct = voltage_drop * 1000 / (end_pct - start_pct)

        print(f"{name}:")
        print(f"  {start_point['voltage']:.3f}V -> {end_point['voltage']:.3f}V")
        print(f"  {voltage_drop*1000:.0f}mV drop over 25% capacity = {mv_per_pct:.1f} mV/% capacity")
        print()

    # Calculate correction factor for standby measurement region
    print("=" * 60)
    print("Correction Factor for Standby Test (3.66V -> 3.62V region)")
    print("=" * 60)

    # Find data points around 3.66V and 3.62V
    v_high = 3.66
    v_low = 3.62

    # Find times at these voltages
    high_points = [d for d in data if abs(d['voltage'] - v_high) < 0.02]
    low_points = [d for d in data if abs(d['voltage'] - v_low) < 0.02]

    if high_points and low_points:
        # Average times
        avg_high_time = sum(d['time'] for d in high_points) / len(high_points)
        avg_low_time = sum(d['time'] for d in low_points) / len(low_points)

        time_for_40mv = abs(avg_low_time - avg_high_time)

        # What % of capacity is 40mV in this region?
        pct_capacity = (time_for_40mv / total_time) * 100

        print(f"In constant-load test, 3.66V -> 3.62V took ~{time_for_40mv:.0f} seconds")
        print(f"This represents {pct_capacity:.2f}% of total capacity")
        print()

        # Now we can correct the standby measurement
        # Standby test: 3.66V -> 3.62V in 15 min
        # If this represents X% capacity, then:
        standby_time = 15 * 60  # 15 minutes in seconds
        standby_drain_pct = pct_capacity
        standby_drain_rate = (standby_drain_pct / standby_time) * 3600  # per hour
        standby_current = (standby_drain_rate / 100) * 250  # mA

        print(f"Standby test (3.66V -> 3.62V in 15 min):")
        print(f"  Corrected drain: {standby_drain_pct:.2f}% capacity")
        print(f"  Corrected drain rate: {standby_drain_rate:.1f}%/hour")
        print(f"  Corrected current: {standby_current:.1f} mA")
    else:
        print("Could not find enough data points in the 3.62-3.66V range")

if __name__ == '__main__':
    data = load_discharge_data()
    smoothed = moving_average(data, window=15)
    analyze_curve(smoothed)
