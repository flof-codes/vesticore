#!/usr/bin/env python3
"""
Active Standby Battery Test

Measures battery drain while device is connected but idle.
Polls every 30 seconds and saves to CSV until disconnected or timeout.

Usage:
    python test_active_standby.py
    python test_active_standby.py --duration 20 --poll-interval 15
"""

import argparse
import asyncio
import csv
from datetime import datetime
from pathlib import Path

from ble_client import VestiCoreBLEClient

BATTERY_MIN = 3.0  # V at 0%
BATTERY_MAX = 4.2  # V at 100%


def percentage_to_voltage(percentage: float) -> float:
    """Convert battery percentage to voltage."""
    return (percentage / 100.0) * (BATTERY_MAX - BATTERY_MIN) + BATTERY_MIN


async def run_active_standby_test(
    device_name: str,
    duration_minutes: float,
    poll_interval_sec: float,
    output_file: str
) -> None:
    """Run the active standby test.

    Args:
        device_name: BLE device name to connect to
        duration_minutes: Maximum test duration in minutes
        poll_interval_sec: Seconds between battery readings
        output_file: CSV output file path
    """
    client = VestiCoreBLEClient(device_name)

    print("=" * 60)
    print("VestiCore Active Standby Test")
    print("=" * 60)
    print(f"Device: {device_name}")
    print(f"Duration: {duration_minutes} minutes (max)")
    print(f"Poll interval: {poll_interval_sec} seconds")
    print(f"Output file: {output_file}")
    print("-" * 60)

    # Connect to device
    print("\nConnecting to device...")
    if not await client.wait_for_device(timeout=60):
        print("ERROR: Could not connect to device")
        return

    print("Connected!")
    start_time = datetime.now()

    # Open CSV file
    csv_path = Path(output_file)
    csv_file = open(csv_path, 'w', newline='')
    writer = csv.writer(csv_file)
    writer.writerow(['timestamp', 'elapsed_sec', 'voltage', 'percentage'])

    readings_count = 0
    first_battery = None
    last_battery = None

    try:
        duration_sec = duration_minutes * 60
        elapsed = 0

        while elapsed < duration_sec:
            # Get battery reading
            battery = await client.get_battery()

            if battery is None:
                print(f"WARNING: Failed to read battery at {elapsed:.0f}s")
            else:
                now = datetime.now()
                elapsed = (now - start_time).total_seconds()
                voltage = percentage_to_voltage(battery)

                if first_battery is None:
                    first_battery = battery

                last_battery = battery
                readings_count += 1

                # Write to CSV
                writer.writerow([
                    now.isoformat(),
                    round(elapsed, 1),
                    round(voltage, 3),
                    round(battery, 1)
                ])
                csv_file.flush()

                print(f"[{elapsed:6.1f}s] {battery:5.1f}% ({voltage:.3f}V)")

            # Wait for next poll
            await asyncio.sleep(poll_interval_sec)
            elapsed = (datetime.now() - start_time).total_seconds()

        print("\nTest completed (duration reached)")

    except asyncio.CancelledError:
        print("\nTest cancelled")
    except Exception as e:
        if "disconnected" in str(e).lower():
            print("\nDevice disconnected")
        else:
            print(f"\nConnection lost: {e}")
    finally:
        csv_file.close()

        try:
            await client.disconnect()
        except Exception:
            pass

        # Print summary
        print("\n" + "=" * 60)
        print("Test Summary")
        print("=" * 60)
        end_time = datetime.now()
        total_duration = (end_time - start_time).total_seconds()

        print(f"Start time: {start_time.strftime('%Y-%m-%d %H:%M:%S')}")
        print(f"End time: {end_time.strftime('%Y-%m-%d %H:%M:%S')}")
        print(f"Duration: {total_duration:.1f}s ({total_duration/60:.2f} min)")
        print(f"Readings: {readings_count}")

        if first_battery is not None and last_battery is not None:
            drain = first_battery - last_battery
            drain_per_hour = (drain / total_duration) * 3600 if total_duration > 0 else 0
            print(f"Battery: {first_battery:.1f}% -> {last_battery:.1f}%")
            print(f"Drain: {drain:.2f}%")
            print(f"Drain rate: {drain_per_hour:.3f}%/hour")

        print(f"\nResults saved to: {output_file}")
        print("=" * 60)


def main():
    parser = argparse.ArgumentParser(
        description="VestiCore Active Standby Battery Test"
    )
    parser.add_argument(
        "--device",
        default="VestiCore-1",
        help="Device name to connect to (default: VestiCore-1)"
    )
    parser.add_argument(
        "--duration",
        type=float,
        default=15.0,
        help="Max test duration in minutes (default: 15)"
    )
    parser.add_argument(
        "--poll-interval",
        type=float,
        default=30.0,
        help="Seconds between readings (default: 30)"
    )
    parser.add_argument(
        "--output",
        default=None,
        help="Output CSV file (default: active_standby_YYYYMMDD_HHMMSS.csv)"
    )

    args = parser.parse_args()

    # Generate default output filename
    if args.output is None:
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        args.output = f"active_standby_{timestamp}.csv"

    asyncio.run(run_active_standby_test(
        device_name=args.device,
        duration_minutes=args.duration,
        poll_interval_sec=args.poll_interval,
        output_file=args.output
    ))


if __name__ == "__main__":
    main()
