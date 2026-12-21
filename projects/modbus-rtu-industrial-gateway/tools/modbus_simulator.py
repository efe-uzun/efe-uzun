#!/usr/bin/env python3
"""Hardware-free Modbus RTU frame simulator (standard library only)."""

import argparse
import json
import struct


def crc16(data: bytes) -> int:
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc & 0xFFFF


def add_crc(payload: bytes) -> bytes:
    return payload + struct.pack("<H", crc16(payload))


def valid_crc(frame: bytes) -> bool:
    return len(frame) >= 4 and struct.unpack("<H", frame[-2:])[0] == crc16(frame[:-2])


class ModbusSlave:
    def __init__(self, unit_id=1):
        self.unit_id = unit_id
        self.input_registers = [2250, 5000, 1200, 350] + [0] * 60
        self.holding_registers = [1000, 0] + [0] * 62

    def handle(self, frame: bytes) -> bytes:
        if not valid_crc(frame) or frame[0] != self.unit_id:
            return b""
        unit, function = frame[0], frame[1]
        if function in (0x03, 0x04):
            if len(frame) != 8:
                return b""
            start, quantity = struct.unpack(">HH", frame[2:6])
            if quantity == 0 or quantity > (125 if function == 3 else 125) or start + quantity > 64:
                return self.exception(unit, function, 0x02)
            bank = self.holding_registers if function == 3 else self.input_registers
            payload = bytes([unit, function, quantity * 2]) + b"".join(
                struct.pack(">H", value) for value in bank[start:start + quantity]
            )
            return add_crc(payload)
        if function == 0x06:
            if len(frame) != 8:
                return b""
            address, value = struct.unpack(">HH", frame[2:6])
            if address >= 64:
                return self.exception(unit, function, 0x02)
            if (address == 0 and not 100 <= value <= 60000) or (address == 1 and value > 1):
                return self.exception(unit, function, 0x03)
            self.holding_registers[address] = value
            return frame
        if function == 0x10:
            if len(frame) < 9:
                return b""
            start, quantity = struct.unpack(">HH", frame[2:6])
            byte_count = frame[6]
            if quantity == 0 or quantity > 123 or byte_count != quantity * 2 or len(frame) != 9 + byte_count:
                return b""
            if start + quantity > 64:
                return self.exception(unit, function, 0x02)
            values = list(struct.unpack(">" + "H" * quantity, frame[7:-2]))
            for offset, value in enumerate(values):
                address = start + offset
                if (address == 0 and not 100 <= value <= 60000) or (address == 1 and value > 1):
                    return self.exception(unit, function, 0x03)
            self.holding_registers[start:start + quantity] = values
            return add_crc(struct.pack(">BBHH", unit, function, start, quantity))
        return self.exception(unit, function, 0x01)

    @staticmethod
    def exception(unit, function, code):
        return add_crc(bytes([unit, function | 0x80, code]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--unit", type=int, default=1)
    args = parser.parse_args()
    slave = ModbusSlave(args.unit)
    print("Modbus RTU simulator ready. Enter request frames as hex; Ctrl+C to exit.")
    while True:
        try:
            raw = input("request> ").strip().replace(" ", "")
        except EOFError:
            break
        if not raw:
            continue
        try:
            request = bytes.fromhex(raw)
        except ValueError:
            print("Invalid hexadecimal input")
            continue
        response = slave.handle(request)
        print(json.dumps({
            "request_crc_valid": valid_crc(request),
            "response_hex": response.hex(" ").upper(),
            "response_crc_valid": valid_crc(response) if response else False,
        }))


if __name__ == "__main__":
    main()
