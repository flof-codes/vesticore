#!/usr/bin/env python3
"""
Battery Discharge/Runtime Test

Runs continuous exercises until device powers off.
Measures total runtime under load.

Usage:
    python test_discharge.py --exercise-duration 60 --poll-interval 10 --output discharge_results.csv
"""

import argparse
import asyncio
import csv
import sys
from datetime import datetime
from pathlib import Path

from ble_client import VestiCoreBLEClient
from exercise_config import get_exercise_config, get_keepalive_config

# Keep-alive interval to prevent device sleep (device sleeps after 15 min)
KEEPALIVE_INTERVAL_SEC = 600  # 10 minutes


class DischargeTest:
    """Battery discharge test runner."""

    def __init__(
        self,
        device_name: str,
        exercise_duration: int,
        poll_interval: int,
        output_file: str,
        idle_mode: bool = False
    ):
        self.device_name = device_name
        self.exercise_duration = exercise_duration
        self.poll_interval = poll_interval
        self.output_file = output_file
        self.idle_mode = idle_mode

        self.client = VestiCoreBLEClient(device_name)
        self.exercise_count = 0
        self.exercise_ended = asyncio.Event()
        self.exercise_started = asyncio.Event()
        self.disconnected = asyncio.Event()
        self.running = True
        self.last_activity_time = datetime.now()

    def _on_disconnect(self) -> None:
        """Handle device disconnection."""
        self.running = False
        self.disconnected.set()
        self.exercise_ended.set()

    def _on_notification(self, data: str) -> None:
        """Handle notifications to detect exercise start/end."""
        if "EXERCISE_START" in data or "exercise_start" in data.lower():
            self.exercise_started.set()
            self.last_activity_time = datetime.now()
        if "EXERCISE_END" in data or "exercise_end" in data.lower():
            self.exercise_ended.set()
            self.last_activity_time = datetime.now()

    async def start_exercise(self, keepalive: bool = False) -> bool:
        """Start a new exercise.

        Args:
            keepalive: If True, start a minimal keep-alive exercise instead

        Returns:
            True if exercise started successfully
        """
        self.exercise_ended.clear()
        self.exercise_started.clear()

        if keepalive:
            config = get_keepalive_config()
        else:
            config = get_exercise_config(self.exercise_duration)

        # Send exercise config
        send_result = await self.client.send_exercise(config)

        # Wait briefly for exercise start notification as confirmation
        try:
            await asyncio.wait_for(self.exercise_started.wait(), timeout=2.0)
            if not keepalive:
                self.exercise_count += 1
            self.last_activity_time = datetime.now()
            return True
        except asyncio.TimeoutError:
            # No start notification - check if send succeeded
            if send_result:
                # Send succeeded but no notification - might still have started
                if not keepalive:
                    self.exercise_count += 1
                self.last_activity_time = datetime.now()
                return True
            return False

    async def wait_for_exercise_end(self, timeout: float) -> bool:
        """Wait for exercise to end.

        Returns:
            True if exercise ended normally, False if timeout or disconnect
        """
        try:
            await asyncio.wait_for(self.exercise_ended.wait(), timeout=timeout)
            return not self.disconnected.is_set()
        except asyncio.TimeoutError:
            # Exercise probably ended, just didn't get the notification
            return True

    async def run(self) -> None:
        """Run the discharge test."""
        mode_str = "IDLE (keep-alive only)" if self.idle_mode else "ACTIVE (continuous exercises)"
        print("=" * 60)
        print("VestiCore Battery Discharge Test")
        print("=" * 60)
        print(f"Device: {self.device_name}")
        print(f"Mode: {mode_str}")
        if not self.idle_mode:
            print(f"Exercise duration: {self.exercise_duration} seconds")
        print(f"Poll interval: {self.poll_interval} seconds")
        print(f"Output file: {self.output_file}")
        print("-" * 60)
        print("\nConnecting to device...")

        # Set up callbacks
        self.client.set_disconnect_callback(self._on_disconnect)
        self.client.set_notification_callback(self._on_notification)

        # Connect
        if not await self.client.connect():
            print("ERROR: Failed to connect to device")
            return

        # Get initial battery
        initial_battery = await self.client.get_battery()
        if initial_battery is None:
            print("ERROR: Failed to read initial battery level")
            await self.client.disconnect()
            return

        print(f"\nInitial battery: {initial_battery:.1f}%")
        if initial_battery < 95:
            print("WARNING: Battery not fully charged. For accurate results, start at 100%")

        # Open CSV file
        csv_path = Path(self.output_file)
        csv_file = open(csv_path, 'w', newline='')
        writer = csv.writer(csv_file)
        writer.writerow(['timestamp', 'elapsed_sec', 'percentage', 'exercise_count', 'mode'])

        start_time = datetime.now()
        last_battery = initial_battery

        print(f"\nDischarge test started ({mode_str}). Will run until device powers off.\n")
        print(f"{'Time':<20} {'Elapsed':>10} {'Battery':>10} {'Exercise':>10} {'Rate':<15}")
        print("-" * 70)

        # Write initial reading
        writer.writerow([
            start_time.isoformat(),
            0,
            round(initial_battery, 1),
            0,
            "idle" if self.idle_mode else "active"
        ])
        csv_file.flush()

        try:
            if not self.idle_mode:
                # Start first exercise
                if not await self.start_exercise():
                    print("WARNING: Initial exercise start returned false, but may have started")
                    # Don't return - exercise might have started despite error

            last_poll_time = datetime.now()
            last_keepalive_time = datetime.now()

            while self.running:
                # Wait a bit
                await asyncio.sleep(1)

                # Check for disconnect
                if self.disconnected.is_set():
                    break

                now = datetime.now()

                # Keep-alive check (for idle mode or as backup)
                time_since_activity = (now - self.last_activity_time).total_seconds()
                if time_since_activity >= KEEPALIVE_INTERVAL_SEC:
                    print(f"[{now.strftime('%H:%M:%S')}] Sending keep-alive...")
                    await self.start_exercise(keepalive=True)
                    # Wait for keepalive to complete
                    await asyncio.sleep(2)

                # Poll battery at intervals
                if (now - last_poll_time).total_seconds() >= self.poll_interval:
                    last_poll_time = now

                    # Get battery
                    battery = await self.client.get_battery()
                    if battery is None:
                        if not self.client.is_connected():
                            break
                        continue

                    # Calculate stats
                    elapsed = (now - start_time).total_seconds()
                    drain_rate = (initial_battery - battery) / (elapsed / 3600) if elapsed > 0 else 0

                    # Write to CSV
                    writer.writerow([
                        now.isoformat(),
                        int(elapsed),
                        round(battery, 1),
                        self.exercise_count,
                        "idle" if self.idle_mode else "active"
                    ])
                    csv_file.flush()

                    # Print status
                    rate_str = f"{drain_rate:.1f}%/hr" if elapsed > 60 else "calculating..."
                    print(f"{now.strftime('%H:%M:%S'):<20} {int(elapsed):>10}s {battery:>9.1f}% {self.exercise_count:>10} {rate_str:<15}")

                    last_battery = battery

                # Check if exercise ended (only in active mode)
                if not self.idle_mode and self.exercise_ended.is_set() and not self.disconnected.is_set():
                    # Small delay then start next exercise
                    await asyncio.sleep(2)
                    if self.running:
                        if not await self.start_exercise():
                            print("WARNING: Failed to start next exercise, retrying...")
                            await asyncio.sleep(5)

        except KeyboardInterrupt:
            print("\n\nTest interrupted by user")
            await self.client.stop_exercise()
        except Exception as e:
            print(f"\nERROR: {e}")
        finally:
            csv_file.close()

            # Print summary
            end_time = datetime.now()
            total_time = (end_time - start_time).total_seconds()
            print("\n" + "=" * 60)
            print("DEVICE POWERED OFF - Test Complete")
            print("=" * 60)
            print("Test Summary")
            print("-" * 60)
            print(f"Total runtime: {total_time/60:.1f} minutes ({total_time/3600:.2f} hours)")
            print(f"Initial battery: {initial_battery:.1f}%")
            print(f"Final battery: {last_battery:.1f}%")
            print(f"Total drain: {initial_battery - last_battery:.1f}%")
            print(f"Exercises completed: {self.exercise_count}")
            if total_time > 60:
                rate = (initial_battery - last_battery) / (total_time / 3600)
                print(f"Average drain rate: {rate:.1f}%/hour")
            print(f"Results saved to: {self.output_file}")
            print("=" * 60)

            try:
                await self.client.disconnect()
            except Exception:
                pass


def main():
    parser = argparse.ArgumentParser(
        description="VestiCore Battery Discharge Test"
    )
    parser.add_argument(
        "--device",
        default="VestiCore-1",
        help="Device name to connect to (default: VestiCore-1)"
    )
    parser.add_argument(
        "--exercise-duration",
        type=int,
        default=60,
        help="Duration of each exercise in seconds (default: 60)"
    )
    parser.add_argument(
        "--poll-interval",
        type=int,
        default=10,
        help="Seconds between battery polls (default: 10)"
    )
    parser.add_argument(
        "--output",
        default=None,
        help="Output CSV file (default: discharge_YYYYMMDD_HHMMSS.csv)"
    )
    parser.add_argument(
        "--idle",
        action="store_true",
        help="Idle mode: only monitor battery without running exercises (sends keep-alive every 10 min)"
    )
    parser.add_argument(
        "--debug",
        action="store_true",
        help="Enable debug output for BLE communication"
    )

    args = parser.parse_args()

    # Generate default output filename
    if args.output is None:
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        mode = "idle" if args.idle else "discharge"
        args.output = f"{mode}_{timestamp}.csv"

    test = DischargeTest(
        device_name=args.device,
        exercise_duration=args.exercise_duration,
        poll_interval=args.poll_interval,
        output_file=args.output,
        idle_mode=args.idle
    )

    # Enable debug if requested
    if args.debug:
        test.client.debug = True

    asyncio.run(test.run())


if __name__ == "__main__":
    main()
