"""BLE client for VestiCore device communication."""

import asyncio
import json
import re
from typing import Callable, Optional
from bleak import BleakClient, BleakScanner
from bleak.exc import BleakError


# VestiCore BLE UUIDs
SERVICE_UUID = "12345678-1234-5678-1234-56789abcdef0"
TX_CHAR_UUID = "12345678-1234-5678-1234-56789abcdef1"  # Device -> App (Notify)
RX_CHAR_UUID = "12345678-1234-5678-1234-56789abcdef2"  # App -> Device (Write)

# Default chunk size for BLE writes (conservative - works without MTU negotiation)
DEFAULT_CHUNK_SIZE = 20
# RX characteristic max length is 512 bytes (see device BLE attribute table).
MAX_WRITE_SIZE = 512
# Conservative pacing between chunks to avoid dropped writes.
CHUNK_DELAY_SEC = 0.1


class VestiCoreBLEClient:
    """BLE client for VestiCore device."""

    def __init__(self, device_name: str = "VestiCore-1", debug: bool = False):
        self.device_name = device_name
        self.debug = debug
        self.client: Optional[BleakClient] = None
        self._response_buffer = ""
        self._response_event = asyncio.Event()
        self._response_data: Optional[str] = None
        self._disconnect_callback: Optional[Callable] = None
        self._notification_callback: Optional[Callable[[str], None]] = None
        self._mtu: int = DEFAULT_CHUNK_SIZE
        self._write_chunk_size: int = DEFAULT_CHUNK_SIZE

    def set_disconnect_callback(self, callback: Callable) -> None:
        """Set callback for disconnect events."""
        self._disconnect_callback = callback

    def set_notification_callback(self, callback: Callable[[str], None]) -> None:
        """Set callback for all notifications (for exercise end detection)."""
        self._notification_callback = callback

    def _handle_disconnect(self, client: BleakClient) -> None:
        """Handle disconnection event."""
        print(f"[BLE] Disconnected from {self.device_name}")
        if self._disconnect_callback:
            self._disconnect_callback()

    def _handle_notification(self, sender, data: bytearray) -> None:
        """Handle incoming notifications from device.

        Args:
            sender: BleakGATTCharacteristic that sent the notification
            data: The notification data
        """
        try:
            text = data.decode('utf-8')
            if self.debug:
                print(f"[BLE DEBUG] Received ({len(data)} bytes): {repr(text)}")
            self._response_buffer += text

            # Notify callback of all data (for exercise end detection)
            if self._notification_callback:
                self._notification_callback(text)

            # Try to extract JSON from buffer
            json_data = self._extract_json(self._response_buffer)
            if json_data:
                self._response_data = json_data
                self._response_buffer = ""
                self._response_event.set()
        except UnicodeDecodeError:
            # Binary data, ignore for command responses
            if self.debug:
                print(f"[BLE DEBUG] Binary data received: {len(data)} bytes")

    def _extract_json(self, text: str) -> Optional[str]:
        """Extract JSON object from text buffer.

        Handles cases where JSON is preceded by console output or other text.
        """
        if not text:
            return None

        # Find all potential JSON objects in the buffer
        # Look for patterns like {"parameter":...}
        start_idx = 0
        while True:
            # Find next '{'
            brace_pos = text.find('{', start_idx)
            if brace_pos == -1:
                return None

            # Try to parse JSON starting from this position
            remaining = text[brace_pos:]

            # Count braces to find potential end
            brace_count = 0
            for i, char in enumerate(remaining):
                if char == '{':
                    brace_count += 1
                elif char == '}':
                    brace_count -= 1
                    if brace_count == 0:
                        # Found matching closing brace
                        potential_json = remaining[:i+1]
                        try:
                            json.loads(potential_json)
                            if self.debug:
                                print(f"[BLE DEBUG] Extracted JSON: {potential_json}")
                            return potential_json
                        except json.JSONDecodeError:
                            # Not valid JSON, try next '{'
                            break

            start_idx = brace_pos + 1

    async def scan_for_device(self, timeout: float = 10.0) -> Optional[str]:
        """Scan for VestiCore device.

        Args:
            timeout: Scan timeout in seconds

        Returns:
            Device address if found, None otherwise
        """
        print(f"[BLE] Scanning for {self.device_name}...")
        devices = await BleakScanner.discover(timeout=timeout)
        for device in devices:
            if device.name and self.device_name in device.name:
                print(f"[BLE] Found device: {device.name} ({device.address})")
                return device.address
        return None

    async def connect(self, address: Optional[str] = None) -> bool:
        """Connect to VestiCore device.

        Args:
            address: Device address. If None, will scan for device.

        Returns:
            True if connected successfully
        """
        if address is None:
            address = await self.scan_for_device()
            if address is None:
                print(f"[BLE] Device {self.device_name} not found")
                return False

        try:
            self.client = BleakClient(
                address,
                disconnected_callback=self._handle_disconnect
            )
            await self.client.connect()
            print(f"[BLE] Connected to {self.device_name}")

            # Get MTU (subtract 3 for ATT header)
            self._mtu = max(self.client.mtu_size - 3, DEFAULT_CHUNK_SIZE)
            # Cap at characteristic length to avoid oversized writes.
            self._write_chunk_size = min(self._mtu, MAX_WRITE_SIZE)
            if self.debug:
                print(f"[BLE DEBUG] MTU: {self.client.mtu_size}, chunk size: {self._write_chunk_size}")

            # Subscribe to TX notifications
            await self.client.start_notify(TX_CHAR_UUID, self._handle_notification)
            print("[BLE] Subscribed to notifications")

            # Small delay for device to be ready
            await asyncio.sleep(0.2)
            return True
        except BleakError as e:
            print(f"[BLE] Connection failed: {e}")
            return False

    async def disconnect(self) -> None:
        """Disconnect from device."""
        if self.client and self.client.is_connected:
            try:
                await self.client.stop_notify(TX_CHAR_UUID)
            except BleakError:
                pass
            await self.client.disconnect()
            print("[BLE] Disconnected")

    def is_connected(self) -> bool:
        """Check if connected to device."""
        return self.client is not None and self.client.is_connected

    async def send_command(self, command: str, timeout: float = 5.0) -> Optional[str]:
        """Send command and wait for response.

        Args:
            command: Command string (without newline)
            timeout: Response timeout in seconds

        Returns:
            Response string or None on timeout
        """
        if not self.is_connected():
            print("[BLE] Not connected")
            return None

        # Clear response state
        self._response_data = None
        self._response_event.clear()
        self._response_buffer = ""

        # Send command with newline
        cmd_bytes = (command + "\n").encode('utf-8')
        try:
            await self.client.write_gatt_char(RX_CHAR_UUID, cmd_bytes)
        except BleakError as e:
            print(f"[BLE] Write failed: {e}")
            return None

        # Wait for response
        try:
            await asyncio.wait_for(self._response_event.wait(), timeout=timeout)
            return self._response_data
        except asyncio.TimeoutError:
            print(f"[BLE] Response timeout for command: {command}")
            return None

    async def get_battery(self) -> Optional[float]:
        """Get battery percentage.

        Returns:
            Battery percentage (0-100) or None on error
        """
        response = await self.send_command("get battery")
        if response:
            try:
                data = json.loads(response)
                if data.get("status") == "success":
                    return float(data.get("value", 0))
            except (json.JSONDecodeError, ValueError) as e:
                print(f"[BLE] Failed to parse battery response: {e}")
        return None

    async def _write_chunked(self, data: bytes, response: bool = True) -> bool:
        """Write data in chunks respecting MTU size.

        Args:
            data: Data to write

        Returns:
            True if all chunks sent successfully
        """
        chunk_size = self._write_chunk_size
        offset = 0

        while offset < len(data):
            chunk = data[offset:offset + chunk_size]
            try:
                # Use write with response for reliable delivery.
                await self.client.write_gatt_char(
                    RX_CHAR_UUID,
                    chunk,
                    response=response
                )
                if self.debug:
                    print(f"[BLE DEBUG] Sent chunk {offset//chunk_size + 1}: {len(chunk)} bytes")
                offset += chunk_size
                # Small delay between chunks to prevent buffer overflow
                if offset < len(data):
                    await asyncio.sleep(CHUNK_DELAY_SEC)
            except BleakError as e:
                print(f"[BLE] Chunk write failed at offset {offset}: {e}")
                return False

        return True

    async def send_exercise(self, config: dict) -> bool:
        """Send exercise configuration to start exercise.

        Args:
            config: Exercise configuration dictionary

        Returns:
            True if exercise started
        """
        if not self.is_connected():
            return False

        # Minify JSON and add newline
        json_str = json.dumps(config, separators=(',', ':'))
        cmd_bytes = (json_str + "\n").encode('utf-8')

        if self.debug:
            print(f"[BLE DEBUG] Sending exercise config: {len(cmd_bytes)} bytes")

        try:
            if len(cmd_bytes) <= self._write_chunk_size:
                # Small config - send in one write
                await self.client.write_gatt_char(RX_CHAR_UUID, cmd_bytes, response=True)
            else:
                # Large config - send in chunks
                if not await self._write_chunked(cmd_bytes, response=True):
                    return False

            print(f"[BLE] Exercise config sent ({len(cmd_bytes)} bytes)")
            return True
        except BleakError as e:
            print(f"[BLE] Failed to send exercise: {e}")
            return False

    async def stop_exercise(self) -> bool:
        """Stop current exercise.

        Returns:
            True if stop command sent
        """
        response = await self.send_command("stop")
        return response is not None

    async def wait_for_device(self, timeout: float = 300.0, poll_interval: float = 5.0) -> bool:
        """Wait for device to appear and connect.

        Args:
            timeout: Maximum wait time in seconds
            poll_interval: Time between scan attempts

        Returns:
            True if connected
        """
        elapsed = 0.0
        while elapsed < timeout:
            address = await self.scan_for_device(timeout=poll_interval)
            if address:
                if await self.connect(address):
                    return True
            elapsed += poll_interval
            print(f"[BLE] Waiting for device... ({int(elapsed)}s)")
        return False


async def main():
    """Test the BLE client."""
    import sys
    debug = "--debug" in sys.argv

    client = VestiCoreBLEClient(debug=debug)

    if await client.connect():
        # Small delay to let device settle after connection
        await asyncio.sleep(0.5)

        print("Testing battery command...")
        battery = await client.get_battery()
        if battery is not None:
            print(f"Battery: {battery:.1f}%")
        else:
            print("Failed to get battery reading")

        await client.disconnect()


if __name__ == "__main__":
    asyncio.run(main())
