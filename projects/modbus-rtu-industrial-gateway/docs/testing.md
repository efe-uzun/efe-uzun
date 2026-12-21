# Testing without RS-485 hardware

## Python simulator

Run:

```bash
python tools/modbus_simulator.py
```

Enter a Modbus RTU request as hexadecimal bytes. For example, read two holding registers starting at address zero:

```text
01 03 00 00 00 02 C4 0B
```

The simulator prints the response as hexadecimal and reports CRC validity. It models the default register map and supported function codes.

Run automated simulator tests:

```bash
python -m unittest discover -s tests -v
```

## Native C++ tests

From this project directory:

```bash
pio test -e native
```

These tests exercise the C++ CRC, frame parser, register map, exception responses, and write validation without an ESP32.

## ESP32 firmware compilation

```bash
pio run -e esp32dev
```

A successful compile does not establish electrical compatibility, RS-485 signal integrity, or interoperability with a physical Modbus master. Those require hardware validation.
