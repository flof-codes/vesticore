#!/usr/bin/env python3
"""
Battery Charging Test

Monitors battery charging from low/empty to full.
Logs percentage over time to CSV file.

Usage:
    python test_charging.py --poll-interval 30 --output charging_results.csv
"""

import argparse
import asyncio
import csv
import sys
from datetime import datetime
from pathlib import Path

from ble_client import VestiCoreBLEClient


async def run_charging_test(
    device_name: str,
    poll_interval: int,
    output_file: str,
    stable_threshold: int = 5,
    debug: bool = False
) -> None:
    """Run the charging test.

    Args:
        device_name: BLE device name to connect to
        poll_interval: Seconds between battery polls
        output_file: CSV output file path
        stable_threshold: Number of stable readings before considering charge complete
        debug: Enable BLE debug output
    """
    client = VestiCoreBLEClient(device_name, debug=debug)

    print("=" * 60)
    print("VestiCore Battery Charging Test")
    print("=" * 60)
    print(f"Device: {device_name}")
    print(f"Poll interval: {poll_interval} seconds")
    print(f"Output file: {output_file}")
    print("-" * 60)
    print("\nWaiting for device to appear (connect charger to start)...")

    # Wait for device
    if not await client.wait_for_device(timeout=600):
        print("ERROR: Device not found within 10 minutes")
        return

    # Open CSV file
    csv_path = Path(output_file)
    csv_file = open(csv_path, 'w', newline='')
    writer = csv.writer(csv_file)
    writer.writerow(['timestamp', 'elapsed_sec', 'percentage'])

    start_time = datetime.now()
    last_percentage = None
    stable_count = 0

    print("\nCharging test started. Press Ctrl+C to stop.\n")
    print(f"{'Time':<20} {'Elapsed':>10} {'Battery':>10} {'Status':<15}")
    print("-" * 60)

    try:
        while True:
            # Get battery reading
            percentage = await client.get_battery()

            if percentage is None:
                print("WARNING: Failed to read battery")
                # Try to reconnect
                if not client.is_connected():
                    print("Attempting to reconnect...")
                    if not await client.wait_for_device(timeout=60):
                        print("ERROR: Lost connection, could not reconnect")
                        break
                await asyncio.sleep(poll_interval)
                continue

            # Calculate elapsed time
            now = datetime.now()
            elapsed = (now - start_time).total_seconds()

            # Write to CSV
            writer.writerow([
                now.isoformat(),
                int(elapsed),
                round(percentage, 1)
            ])
            csv_file.flush()

            # Determine status
            status = ""
            if last_percentage is not None:
                diff = percentage - last_percentage
                if diff > 0.1:
                    status = f"+{diff:.1f}%"
                    stable_count = 0
                elif diff < -0.1:
                    status = f"{diff:.1f}%"
                    stable_count = 0
                else:
                    stable_count += 1
                    status = f"stable ({stable_count})"

            # Print status
            print(f"{now.strftime('%H:%M:%S'):<20} {int(elapsed):>10}s {percentage:>9.1f}% {status:<15}")

            # Check for charging complete
            if percentage >= 100.0:
                print("\n" + "=" * 60)
                print("CHARGING COMPLETE - Battery at 100%")
                break

            if stable_count >= stable_threshold:
                print("\n" + "=" * 60)
                print(f"CHARGING COMPLETE - Battery stable at {percentage:.1f}%")
                break

            last_percentage = percentage
            await asyncio.sleep(poll_interval)

    except KeyboardInterrupt:
        print("\n\nTest interrupted by user")
    except Exception as e:
        print(f"\nERROR: {e}")
    finally:
        csv_file.close()
        await client.disconnect()

        # Print summary
        end_time = datetime.now()
        total_time = (end_time - start_time).total_seconds()
        print("=" * 60)
        print("Test Summary")
        print("-" * 60)
        print(f"Total duration: {total_time/60:.1f} minutes")
        print(f"Final battery: {last_percentage:.1f}%" if last_percentage else "Unknown")
        print(f"Results saved to: {output_file}")
        print("=" * 60)


def main():
    parser = argparse.ArgumentParser(
        description="VestiCore Battery Charging Test"
    )
    parser.add_argument(
        "--device",
        default="VestiCore-1",
        help="Device name to connect to (default: VestiCore-1)"
    )
    parser.add_argument(
        "--poll-interval",
        type=int,
        default=30,
        help="Seconds between battery polls (default: 30)"
    )
    parser.add_argument(
        "--output",
        default=None,
        help="Output CSV file (default: charging_YYYYMMDD_HHMMSS.csv)"
    )
    parser.add_argument(
        "--stable-threshold",
        type=int,
        default=5,
        help="Number of stable readings for charge complete (default: 5)"
    )
    parser.add_argument(
        "--debug",
        action="store_true",
        help="Enable BLE debug output"
    )

    args = parser.parse_args()

    # Generate default output filename
    if args.output is None:
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        args.output = f"charging_{timestamp}.csv"

    asyncio.run(run_charging_test(
        device_name=args.device,
        poll_interval=args.poll_interval,
        output_file=args.output,
        stable_threshold=args.stable_threshold,
        debug=args.debug
    ))


if __name__ == "__main__":
    main()
