#!/usr/bin/env python3
"""
Battery Standby/Sleep Test

Measures battery drain during sleep cycles.
Requires manual button presses to sleep/wake device.

Usage:
    python test_standby.py --cycles 3 --sleep-hours 1 --output standby_results.csv
"""

import argparse
import asyncio
import csv
from datetime import datetime
from pathlib import Path

from ble_client import VestiCoreBLEClient

BATTERY_SAMPLES = 10
BATTERY_SAMPLE_INTERVAL_SEC = 1.0


async def get_averaged_battery(client: VestiCoreBLEClient) -> float | None:
    """Take multiple battery readings and return the average.

    Args:
        client: Connected BLE client

    Returns:
        Average battery percentage, or None if all readings failed
    """
    readings = []
    for i in range(BATTERY_SAMPLES):
        battery = await client.get_battery()
        if battery is not None:
            readings.append(battery)
            print(f"      Sample {i+1}/{BATTERY_SAMPLES}: {battery:.1f}%")
        else:
            print(f"      Sample {i+1}/{BATTERY_SAMPLES}: failed")

        if i < BATTERY_SAMPLES - 1:
            await asyncio.sleep(BATTERY_SAMPLE_INTERVAL_SEC)

    if not readings:
        return None

    avg = sum(readings) / len(readings)
    print(f"      Average ({len(readings)} samples): {avg:.1f}%")
    return avg


async def run_standby_test(
    device_name: str,
    cycles: int,
    sleep_hours: float,
    output_file: str
) -> None:
    """Run the standby test.

    Args:
        device_name: BLE device name to connect to
        cycles: Number of sleep cycles
        sleep_hours: Hours to sleep per cycle
        output_file: CSV output file path
    """
    client = VestiCoreBLEClient(device_name)

    print("=" * 60)
    print("VestiCore Battery Standby Test")
    print("=" * 60)
    print(f"Device: {device_name}")
    print(f"Sleep cycles: {cycles}")
    print(f"Sleep duration: {sleep_hours} hours per cycle")
    print(f"Output file: {output_file}")
    print("-" * 60)

    # Open CSV file
    csv_path = Path(output_file)
    csv_file = open(csv_path, 'w', newline='')
    writer = csv.writer(csv_file)
    writer.writerow([
        'cycle', 'start_time', 'end_time',
        'start_percentage', 'end_percentage',
        'drain_percent', 'duration_hours'
    ])

    results = []
    total_start_battery = None

    try:
        for cycle in range(1, cycles + 1):
            print(f"\n{'='*60}")
            print(f"CYCLE {cycle} of {cycles}")
            print("=" * 60)

            # Step 1: Connect and measure
            print("\n[1] Connecting to measure battery...")
            if not await client.wait_for_device(timeout=300):
                print("ERROR: Could not connect to device")
                continue

            print("    Taking averaged battery reading...")
            start_battery = await get_averaged_battery(client)
            if start_battery is None:
                print("ERROR: Could not read battery")
                await client.disconnect()
                continue

            if total_start_battery is None:
                total_start_battery = start_battery

            start_time = datetime.now()
            print(f"    Battery: {start_battery:.1f}%")
            print(f"    Time: {start_time.strftime('%H:%M:%S')}")

            # Disconnect before sleep
            await client.disconnect()

            # Step 2: Prompt for sleep
            print(f"\n[2] Put device to sleep:")
            print("    Press and HOLD power button for 3 seconds")
            input("    Press Enter when device is asleep...")

            # Step 3: Wait for sleep duration
            sleep_seconds = sleep_hours * 3600
            print(f"\n[3] Sleeping for {sleep_hours} hour(s)...")
            print(f"    Wake time: {datetime.now().strftime('%H:%M:%S')} + {sleep_hours}h")

            # Show countdown
            remaining = int(sleep_seconds)
            while remaining > 0:
                hours = remaining // 3600
                minutes = (remaining % 3600) // 60
                secs = remaining % 60
                print(f"\r    Time remaining: {hours:02d}:{minutes:02d}:{secs:02d}  ", end="", flush=True)
                await asyncio.sleep(min(60, remaining))  # Update every minute
                remaining -= 60
            print()

            # Step 4: Prompt for wake
            print(f"\n[4] Wake the device:")
            print("    Press power button to wake")
            input("    Press Enter when device LED is on...")

            # Step 5: Connect and measure
            print("\n[5] Connecting to measure battery...")
            if not await client.wait_for_device(timeout=120):
                print("ERROR: Could not connect after wake")
                continue

            print("    Taking averaged battery reading...")
            end_battery = await get_averaged_battery(client)
            if end_battery is None:
                print("ERROR: Could not read battery")
                await client.disconnect()
                continue

            end_time = datetime.now()
            actual_duration = (end_time - start_time).total_seconds() / 3600
            drain = start_battery - end_battery

            print(f"    Battery: {end_battery:.1f}%")
            print(f"    Drain: {drain:.2f}%")
            print(f"    Duration: {actual_duration:.2f} hours")

            # Write to CSV
            writer.writerow([
                cycle,
                start_time.isoformat(),
                end_time.isoformat(),
                round(start_battery, 1),
                round(end_battery, 1),
                round(drain, 2),
                round(actual_duration, 2)
            ])
            csv_file.flush()

            results.append({
                'cycle': cycle,
                'drain': drain,
                'duration': actual_duration,
                'start': start_battery,
                'end': end_battery
            })

            # Keep connected for next cycle or disconnect if last
            if cycle < cycles:
                await client.disconnect()

    except KeyboardInterrupt:
        print("\n\nTest interrupted by user")
    except Exception as e:
        print(f"\nERROR: {e}")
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

        if results:
            total_drain = sum(r['drain'] for r in results)
            total_hours = sum(r['duration'] for r in results)
            avg_drain_per_hour = total_drain / total_hours if total_hours > 0 else 0

            print(f"\nCompleted cycles: {len(results)}")
            print("-" * 40)

            for r in results:
                print(f"Cycle {r['cycle']}: {r['start']:.1f}% -> {r['end']:.1f}% "
                      f"(-{r['drain']:.2f}% in {r['duration']:.2f}h)")

            print("-" * 40)
            print(f"Total drain: {total_drain:.2f}%")
            print(f"Total time: {total_hours:.2f} hours")
            print(f"Average drain rate: {avg_drain_per_hour:.3f}%/hour")

            if avg_drain_per_hour > 0:
                estimated_standby = 100 / avg_drain_per_hour
                print(f"Estimated standby time: {estimated_standby:.0f} hours ({estimated_standby/24:.1f} days)")
        else:
            print("No cycles completed")

        print(f"\nResults saved to: {output_file}")
        print("=" * 60)


def main():
    parser = argparse.ArgumentParser(
        description="VestiCore Battery Standby Test"
    )
    parser.add_argument(
        "--device",
        default="VestiCore-1",
        help="Device name to connect to (default: VestiCore-1)"
    )
    parser.add_argument(
        "--cycles",
        type=int,
        default=3,
        help="Number of sleep cycles (default: 3)"
    )
    parser.add_argument(
        "--sleep-hours",
        type=float,
        default=1.0,
        help="Hours to sleep per cycle (default: 1.0)"
    )
    parser.add_argument(
        "--output",
        default=None,
        help="Output CSV file (default: standby_YYYYMMDD_HHMMSS.csv)"
    )

    args = parser.parse_args()

    # Generate default output filename
    if args.output is None:
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        args.output = f"standby_{timestamp}.csv"

    asyncio.run(run_standby_test(
        device_name=args.device,
        cycles=args.cycles,
        sleep_hours=args.sleep_hours,
        output_file=args.output
    ))


if __name__ == "__main__":
    main()
