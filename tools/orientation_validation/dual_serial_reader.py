#!/usr/bin/env python3
"""
Dual Serial Reader for Orientation Validation

Reads orientation data from VestiCore and BNO086 reference device simultaneously,
timestamps with PC clock, and saves to CSV for analysis.

Usage:
    python dual_serial_reader.py --vesticore /dev/ttyUSB0 --bno086 /dev/ttyUSB1 --output test.csv

Output format:
    pc_time_s,source,pitch,roll,yaw
    0.000,V,12.34,-5.67,0.12
    0.001,L,12.45,-5.60,0.15
    0.001,R,12.23,-5.74,0.09
    0.002,B,12.30,-5.65,0.11
"""

import argparse
import csv
import signal
import sys
import threading
import time
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path
from queue import Queue, Empty
from typing import Optional

try:
    import serial
except ImportError:
    print("Error: pyserial not installed. Run: pip install pyserial")
    sys.exit(1)


@dataclass
class OrientationSample:
    """Single orientation sample with PC timestamp."""
    pc_time_s: float
    source: str  # V, L, R, or B
    pitch: float
    roll: float
    yaw: float


class SerialReader(threading.Thread):
    """Thread that reads from a serial port and puts samples into a queue."""

    def __init__(self, port: str, baud: int, queue: Queue, name: str):
        super().__init__(daemon=True)
        self.port = port
        self.baud = baud
        self.queue = queue
        self.name = name
        self.running = True
        self.start_time: Optional[float] = None
        self.sample_count = 0
        self.error_count = 0

    def run(self):
        try:
            with serial.Serial(self.port, self.baud, timeout=0.1) as ser:
                print(f"[{self.name}] Connected to {self.port} @ {self.baud} baud")

                # Clear any stale data in buffer
                ser.reset_input_buffer()

                lines_read = 0
                while self.running:
                    try:
                        line = ser.readline()
                        if line:
                            lines_read += 1
                            pc_time = time.perf_counter()
                            if self.start_time is None:
                                self.start_time = pc_time

                            self._process_line(line, pc_time)

                            # Debug: show first few lines received
                            if lines_read <= 3:
                                print(f"[{self.name}] First data: {line[:50]}")
                    except serial.SerialException as e:
                        print(f"[{self.name}] Serial error: {e}")
                        break

        except serial.SerialException as e:
            print(f"[{self.name}] Failed to open {self.port}: {e}")

    def _process_line(self, line: bytes, pc_time: float):
        """Parse a line and add to queue if valid."""
        try:
            text = line.decode('utf-8').strip()

            # Skip comments and empty lines
            if not text or text.startswith('#'):
                return

            parts = text.split(',')
            if len(parts) != 4:
                return

            source = parts[0]
            if source not in ('V', 'L', 'R', 'B'):
                return

            pitch = float(parts[1])
            roll = float(parts[2])
            yaw = float(parts[3])

            sample = OrientationSample(
                pc_time_s=pc_time - self.start_time,
                source=source,
                pitch=pitch,
                roll=roll,
                yaw=yaw
            )

            self.queue.put(sample)
            self.sample_count += 1

        except (ValueError, UnicodeDecodeError) as e:
            self.error_count += 1

    def stop(self):
        self.running = False


class DualSerialReader:
    """Manages two serial readers and writes combined output to CSV."""

    def __init__(self, vesticore_port: str, bno086_port: str, output_file: str,
                 baud: int = 921600, guided: bool = False):
        self.queue = Queue()
        self.output_file = output_file
        self.samples: list[OrientationSample] = []
        self.running = True
        self.guided = guided

        # Create readers
        self.vesticore_reader = SerialReader(vesticore_port, baud, self.queue, "VestiCore")
        self.bno086_reader = SerialReader(bno086_port, baud, self.queue, "BNO086")

        # Statistics
        self.stats_interval = 5.0  # seconds
        self.last_stats_time = 0.0

        # Guided test protocol phases
        self.protocol_phases = [
            (0, "FLAT CALIBRATION (0-30s) - Place devices flat on stable surface"),
            (30, "CHANGE POSITION (30-40s) - Tilt to ~30° angle"),
            (40, "TILT CALIBRATION (40-70s) - Hold steady at ~30°"),
            (70, "DROP TESTS - Perform drop tests (30° → 0°), Ctrl+C when done"),
        ]
        self.next_phase_idx = 0
        self.last_beep_time = 0

    def start(self):
        """Start reading from both ports."""
        print(f"\nStarting dual serial reader...")
        print(f"Output file: {self.output_file}")
        print("Press Ctrl+C to stop and save data\n")

        self.vesticore_reader.start()
        self.bno086_reader.start()

        # Wait for both to connect
        time.sleep(1.0)

        # Synchronize start times
        start_time = time.perf_counter()
        self.vesticore_reader.start_time = start_time
        self.bno086_reader.start_time = start_time
        self.last_stats_time = start_time

        # Show first phase immediately if guided
        if self.guided:
            print(f"\n{'='*60}")
            print(f">>> {self.protocol_phases[0][1]}")
            print(f"{'='*60}")
            print(f"    Next phase in {self.protocol_phases[1][0]} seconds...\n")
            self.next_phase_idx = 1

        try:
            while self.running:
                self._collect_samples()
                self._print_stats()

                # Check for phase transitions in guided mode
                if self.guided and self.vesticore_reader.start_time:
                    elapsed = time.perf_counter() - self.vesticore_reader.start_time
                    self._check_protocol_phase(elapsed)

                time.sleep(0.01)  # 10ms polling

        except KeyboardInterrupt:
            print("\n\nStopping...")

        self.stop()

    def _collect_samples(self):
        """Collect all available samples from queue."""
        while True:
            try:
                sample = self.queue.get_nowait()
                self.samples.append(sample)
            except Empty:
                break

    def _check_protocol_phase(self, elapsed: float):
        """Check and announce protocol phase transitions."""
        if not self.guided or self.next_phase_idx >= len(self.protocol_phases):
            return

        phase_time, phase_msg = self.protocol_phases[self.next_phase_idx]

        if elapsed >= phase_time:
            # Announce phase change
            print(f"\n{'='*60}")
            print(f">>> {phase_msg}")
            print(f"{'='*60}\n")

            # Try to play a beep sound (macOS)
            try:
                import subprocess
                subprocess.Popen(['afplay', '/System/Library/Sounds/Glass.aiff'],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            except:
                pass  # Ignore if sound fails

            self.next_phase_idx += 1

            # Show countdown warnings for next phase
            if self.next_phase_idx < len(self.protocol_phases):
                next_time, next_msg = self.protocol_phases[self.next_phase_idx]
                remaining = next_time - elapsed
                print(f"    Next phase in {remaining:.0f} seconds...")

    def _print_stats(self):
        """Print periodic statistics."""
        now = time.perf_counter()
        if now - self.last_stats_time >= self.stats_interval:
            elapsed = now - self.vesticore_reader.start_time if self.vesticore_reader.start_time else 0

            v_count = self.vesticore_reader.sample_count
            b_count = self.bno086_reader.sample_count
            v_rate = v_count / elapsed if elapsed > 0 else 0
            b_rate = b_count / elapsed if elapsed > 0 else 0

            print(f"[Stats] {elapsed:.1f}s | VestiCore: {v_count} samples ({v_rate:.1f}/s) | "
                  f"BNO086: {b_count} samples ({b_rate:.1f}/s) | "
                  f"Total buffered: {len(self.samples)}")

            self.last_stats_time = now

    def stop(self):
        """Stop readers and save data."""
        self.running = False
        self.vesticore_reader.stop()
        self.bno086_reader.stop()

        # Wait for threads to finish
        self.vesticore_reader.join(timeout=1.0)
        self.bno086_reader.join(timeout=1.0)

        # Collect any remaining samples
        self._collect_samples()

        # Save to CSV
        self._save_csv()

    def _save_csv(self):
        """Save all samples to CSV file."""
        if not self.samples:
            print("No samples collected!")
            return

        # Sort by timestamp
        self.samples.sort(key=lambda s: s.pc_time_s)

        # Write CSV
        with open(self.output_file, 'w', newline='') as f:
            writer = csv.writer(f)
            writer.writerow(['pc_time_s', 'source', 'pitch', 'roll', 'yaw'])

            for sample in self.samples:
                writer.writerow([
                    f"{sample.pc_time_s:.6f}",
                    sample.source,
                    f"{sample.pitch:.2f}",
                    f"{sample.roll:.2f}",
                    f"{sample.yaw:.2f}"
                ])

        print(f"\nSaved {len(self.samples)} samples to {self.output_file}")

        # Print summary
        sources = {}
        for sample in self.samples:
            sources[sample.source] = sources.get(sample.source, 0) + 1

        print("Sample counts by source:")
        for source, count in sorted(sources.items()):
            print(f"  {source}: {count}")


def find_serial_ports():
    """List available serial ports."""
    import serial.tools.list_ports
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        print("No serial ports found!")
    else:
        print("Available serial ports:")
        for port in ports:
            print(f"  {port.device}: {port.description}")
    return ports


def main():
    parser = argparse.ArgumentParser(
        description="Read orientation data from VestiCore and BNO086 simultaneously",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
    # List available ports
    python dual_serial_reader.py --list

    # Record data from both devices
    python dual_serial_reader.py --vesticore /dev/ttyUSB0 --bno086 /dev/ttyUSB1

    # Record to specific file
    python dual_serial_reader.py -v /dev/ttyUSB0 -b /dev/ttyUSB1 -o drop_test_001.csv

    # VestiCore only (for testing)
    python dual_serial_reader.py --vesticore /dev/ttyUSB0 --vesticore-only
        """
    )

    parser.add_argument('--list', action='store_true',
                        help='List available serial ports and exit')
    parser.add_argument('-v', '--vesticore', type=str,
                        help='VestiCore serial port (e.g., /dev/ttyUSB0)')
    parser.add_argument('-b', '--bno086', type=str,
                        help='BNO086 reference serial port (e.g., /dev/ttyUSB1)')
    parser.add_argument('-o', '--output', type=str,
                        help='Output CSV file (default: orientation_TIMESTAMP.csv)')
    parser.add_argument('--baud', type=int, default=921600,
                        help='Baud rate (default: 921600)')
    parser.add_argument('--vesticore-only', action='store_true',
                        help='Record from VestiCore only (for testing)')
    parser.add_argument('--guided', '-g', action='store_true',
                        help='Guided mode with timed prompts for calibration protocol')

    args = parser.parse_args()

    if args.list:
        find_serial_ports()
        return

    if not args.vesticore:
        parser.error("--vesticore port is required (use --list to see available ports)")

    if not args.bno086 and not args.vesticore_only:
        parser.error("--bno086 port is required (or use --vesticore-only for single device)")

    # Generate default output filename
    if not args.output:
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        args.output = f"orientation_{timestamp}.csv"

    # Handle single device mode
    if args.vesticore_only:
        # Create a simple single-port reader
        print("VestiCore-only mode")
        args.bno086 = args.vesticore  # Use same port (will fail gracefully)

    reader = DualSerialReader(
        vesticore_port=args.vesticore,
        bno086_port=args.bno086,
        output_file=args.output,
        baud=args.baud,
        guided=args.guided
    )

    reader.start()


if __name__ == '__main__':
    main()
