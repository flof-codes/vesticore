#!/usr/bin/env python3
"""Fit polynomial curve to discharge data."""

import csv
from pathlib import Path
import numpy as np

def load_discharge_data():
    """Load and combine discharge runs."""
    base = Path(__file__).parent / "full_discharge"

    times = []
    voltages = []
    cumulative_time = 0

    # Run 1
    with open(base / "discharge_20251220_203014.csv") as f:
        reader = csv.DictReader(f)
        for row in reader:
            times.append(cumulative_time + int(row['elapsed_sec']))
            voltages.append(float(row['voltage']))
        cumulative_time = times[-1]

    # Run 2 (add small gap for reconnection)
    cumulative_time += 27  # ~27 second gap between runs
    with open(base / "discharge_20251220_210107.csv") as f:
        reader = csv.DictReader(f)
        for row in reader:
            times.append(cumulative_time + int(row['elapsed_sec']))
            voltages.append(float(row['voltage']))

    return np.array(times), np.array(voltages)

def fit_polynomial(times, voltages, degree=4):
    """Fit polynomial: voltage = f(capacity_consumed_pct)"""
    total_time = times[-1]

    # Normalize time to capacity consumed (0-100%)
    capacity_pct = (times / total_time) * 100

    # Fit polynomial: V = a*x^n + b*x^(n-1) + ... + c
    coeffs = np.polyfit(capacity_pct, voltages, degree)
    poly = np.poly1d(coeffs)

    # Calculate R² (coefficient of determination)
    predicted = poly(capacity_pct)
    ss_res = np.sum((voltages - predicted) ** 2)
    ss_tot = np.sum((voltages - np.mean(voltages)) ** 2)
    r_squared = 1 - (ss_res / ss_tot)

    return coeffs, poly, r_squared, capacity_pct

def main():
    times, voltages = load_discharge_data()

    print("=" * 70)
    print("LiPo Discharge Curve - Polynomial Fit")
    print("=" * 70)
    print(f"Data points: {len(times)}")
    print(f"Time range: 0 - {times[-1]} seconds ({times[-1]/60:.1f} min)")
    print(f"Voltage range: {voltages[0]:.3f}V - {voltages[-1]:.3f}V")
    print()

    # Try different polynomial degrees
    for degree in [3, 4, 5]:
        coeffs, poly, r_squared, capacity_pct = fit_polynomial(times, voltages, degree)

        print(f"Degree {degree} polynomial (R² = {r_squared:.6f}):")
        print(f"  V(x) = ", end="")
        terms = []
        for i, c in enumerate(coeffs):
            power = degree - i
            if power == 0:
                terms.append(f"{c:.6e}")
            elif power == 1:
                terms.append(f"{c:.6e}·x")
            else:
                terms.append(f"{c:.6e}·x^{power}")
        print(" + ".join(terms))
        print()

    # Use degree 4 for detailed analysis
    coeffs, poly, r_squared, capacity_pct = fit_polynomial(times, voltages, 4)

    print("=" * 70)
    print("Using Degree 4 Polynomial for Analysis")
    print("=" * 70)
    print(f"R² = {r_squared:.6f}")
    print()

    # Print coefficients in usable format
    print("Coefficients (highest power first):")
    for i, c in enumerate(coeffs):
        print(f"  a{4-i} = {c:.10e}")
    print()

    # Generate smooth curve for reference
    print("Fitted Curve - Voltage vs Capacity Consumed:")
    print("-" * 50)
    print(f"{'Capacity %':>12} {'Fitted V':>12} {'dV/d%':>12}")
    print("-" * 50)

    # Derivative for slope analysis
    poly_deriv = np.polyder(poly)

    for pct in range(0, 101, 5):
        v = poly(pct)
        slope = poly_deriv(pct) * 1000  # mV per %
        print(f"{pct:>12}% {v:>11.3f}V {slope:>11.2f} mV/%")

    print()
    print("=" * 70)
    print("Corrected Standby Current Calculation")
    print("=" * 70)

    # Standby test: 3.660V -> 3.618V in 15 min (901 seconds)
    v_start = 3.660
    v_end = 3.618
    standby_time_sec = 901

    # Find capacity % at each voltage by solving poly(x) = V
    # We need to find x where poly(x) = v_start and poly(x) = v_end

    # Numerical solution
    x_range = np.linspace(0, 100, 10000)
    v_range = poly(x_range)

    # Find closest x for each voltage
    idx_start = np.argmin(np.abs(v_range - v_start))
    idx_end = np.argmin(np.abs(v_range - v_end))

    cap_start = x_range[idx_start]
    cap_end = x_range[idx_end]

    print(f"Standby test: {v_start:.3f}V -> {v_end:.3f}V in {standby_time_sec}s")
    print(f"  Voltage {v_start:.3f}V corresponds to {cap_start:.2f}% capacity consumed")
    print(f"  Voltage {v_end:.3f}V corresponds to {cap_end:.2f}% capacity consumed")
    print(f"  Capacity consumed during test: {cap_end - cap_start:.2f}%")
    print()

    # Calculate current
    capacity_consumed_pct = cap_end - cap_start
    capacity_consumed_mah = (capacity_consumed_pct / 100) * 250  # 250mAh battery
    standby_time_hours = standby_time_sec / 3600
    standby_current = capacity_consumed_mah / standby_time_hours

    print(f"  Capacity consumed: {capacity_consumed_mah:.2f} mAh")
    print(f"  Time: {standby_time_hours:.4f} hours")
    print(f"  Corrected standby current: {standby_current:.1f} mA")
    print()

    # Also calculate drain rate
    drain_rate_per_hour = capacity_consumed_pct / standby_time_hours
    print(f"  Corrected drain rate: {drain_rate_per_hour:.1f}%/hour")

    # Compare with linear assumption
    print()
    print("Comparison with linear assumption:")
    linear_pct = ((v_start - v_end) / (4.2 - 3.0)) * 100
    linear_current = (linear_pct / 100) * 250 / standby_time_hours
    print(f"  Linear assumption: {v_start:.3f}V -> {v_end:.3f}V = {linear_pct:.2f}% of 3.0-4.2V range")
    print(f"  Linear current estimate: {linear_current:.1f} mA")
    print(f"  Correction factor: {standby_current / linear_current:.2f}x")

if __name__ == '__main__':
    main()
