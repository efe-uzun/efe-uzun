import unittest

from tools.modbus_simulator import ModbusSlave, add_crc, crc16, valid_crc


def request(unit, function, address, value):
    payload = bytes([unit, function]) + address.to_bytes(2, "big") + value.to_bytes(2, "big")
    return add_crc(payload)


class ModbusSimulatorTests(unittest.TestCase):
    def setUp(self):
        self.slave = ModbusSlave()

    def test_crc_known_vector(self):
        self.assertEqual(crc16(bytes.fromhex("01 03 00 00 00 0A")), 0xCDC5)

    def test_crc_detects_corruption(self):
        frame = request(1, 3, 0, 1)
        self.assertTrue(valid_crc(frame))
        self.assertFalse(valid_crc(frame[:-1] + bytes([frame[-1] ^ 1])))

    def test_read_holding_registers(self):
        response = self.slave.handle(request(1, 3, 0, 1))
        self.assertTrue(valid_crc(response))
        self.assertEqual(response[:5], bytes.fromhex("01 03 02 03 E8"))

    def test_read_input_registers(self):
        response = self.slave.handle(request(1, 4, 0, 2))
        self.assertEqual(response[:7], bytes.fromhex("01 04 04 08 CA 13 88"))

    def test_write_single_register_echoes_request(self):
        frame = request(1, 6, 1, 1)
        self.assertEqual(self.slave.handle(frame), frame)
        self.assertEqual(self.slave.holding_registers[1], 1)

    def test_invalid_register_value_returns_exception(self):
        response = self.slave.handle(request(1, 6, 1, 2))
        self.assertEqual(response[1:3], bytes([0x86, 0x03]))

    def test_unknown_unit_is_ignored(self):
        self.assertEqual(self.slave.handle(request(2, 3, 0, 1)), b"")

    def test_corrupt_crc_is_ignored(self):
        frame = request(1, 3, 0, 1)
        self.assertEqual(self.slave.handle(frame[:-1] + b"\x00"), b"")

    def test_multiple_register_write(self):
        payload = bytes.fromhex("01 10 00 00 00 02 04 03 E8 00 01")
        response = self.slave.handle(add_crc(payload))
        self.assertEqual(response[:6], bytes.fromhex("01 10 00 00 00 02"))
        self.assertEqual(self.slave.holding_registers[:2], [1000, 1])


if __name__ == "__main__":
    unittest.main()
