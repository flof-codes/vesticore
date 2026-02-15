#!/usr/bin/env python3
"""Add voltage column to battery test CSV files."""

import csv
from pathlib import Path

BATTERY_MIN = 3.0  # V at 0%
BATTERY_MAX = 4.2  # V at 100%

def percentage_to_voltage(percentage: float) -> float:
    """Convert battery percentage to voltage (inverse of firmware formula)."""
    return (percentage / 100.0) * (BATTERY_MAX - BATTERY_MIN) + BATTERY_MIN

def add_voltage_to_csv(filepath: Path) -> None:
    """Add voltage column to a CSV file."""
    # Read existing data
    with open(filepath, 'r') as f:
        reader = csv.DictReader(f)
        rows = list(reader)
        fieldnames = reader.fieldnames

    if not rows or 'percentage' not in fieldnames:
        print(f"  Skipping {filepath.name}: no percentage column")
        return

    if 'voltage' in fieldnames:
        print(f"  Skipping {filepath.name}: voltage column already exists")
        return

    # Find position of percentage column and insert voltage after it
    pct_idx = fieldnames.index('percentage')
    new_fieldnames = fieldnames[:pct_idx + 1] + ['voltage'] + fieldnames[pct_idx + 1:]

    # Add voltage to each row
    for row in rows:
        pct = float(row['percentage'])
        row['voltage'] = f"{percentage_to_voltage(pct):.3f}"

    # Write back
    with open(filepath, 'w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=new_fieldnames)
        writer.writeheader()
        writer.writerows(rows)

    print(f"  Updated {filepath.name}: {len(rows)} rows")

def main():
    base = Path(__file__).parent

    for subdir in ['full_charge', 'full_discharge']:
        dir_path = base / subdir
        if not dir_path.exists():
            print(f"Directory not found: {subdir}")
            continue

        print(f"\nProcessing {subdir}/")
        for csv_file in sorted(dir_path.glob('*.csv')):
            add_voltage_to_csv(csv_file)

if __name__ == '__main__':
    main()
