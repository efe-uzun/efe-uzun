# Modbus RTU Industrial Sensor Gateway

A compact ESP32-based Modbus RTU slave/gateway project for exposing sensor and device telemetry through a documented register map over RS-485. The protocol core is separated from the hardware adapter so its frame parsing, CRC validation, register access, and exception handling can be tested on a desktop.

> **Hardware note:** The firmware targets an ESP32 and an external 3.3 V-compatible RS-485 transceiver. RS-485 is a physical-layer interface; use a properly rated isolated transceiver where the installation requires isolation. This project is not a safety-rated industrial controller.

## Features

- Modbus RTU slave implementation for function codes 0x03, 0x04, 0x06, and 0x10.
- CRC-16/Modbus validation and response generation.
- Holding-register and input-register maps.
- Modbus exception responses for unsupported functions, invalid addresses, and invalid values.
- ESP32 UART adapter with configurable RS-485 driver-enable pin.
- Hardware-free Python frame simulator and tests.
- Native C++ unit tests for protocol and register logic.
- CI builds the ESP32 firmware and runs software tests.

## Default serial configuration

| Setting | Default |
|---|---|
| UART | UART2 |
| Baud rate | 9600 |
| Data format | 8N1 |
| Slave address | 1 |
| RX pin | GPIO 16 |
| TX pin | GPIO 17 |
| RS-485 DE/RE | GPIO 4 |

Confirm the pinout and logic-voltage requirements of your transceiver before wiring. Tie DE and active-low RE together when using one direction-control pin, if that matches the module documentation.

## Register map

All register addresses below are zero-based Modbus protocol addresses. A client library may display them using one-based notation (for example, holding register 40001 may correspond to protocol address 0).

| Type | Address | Description | Scale |
|---|---:|---|---|
| Input | 0 | Temperature | °C × 100, signed int16 |
| Input | 1 | Relative humidity | % × 100, uint16 |
| Input | 2 | Bus voltage | V × 100, uint16 |
| Input | 3 | Current | mA, uint16 |
| Holding | 0 | Sampling interval | milliseconds |
| Holding | 1 | Device mode | 0 = normal, 1 = maintenance |

Sensor values are demo placeholders until a sensor driver is connected. The protocol/register layer is functional independently of physical sensor hardware.

## Build

Install PlatformIO Core, then from this project directory:

```bash
pio run -e esp32dev
```

Native protocol tests:

```bash
pio test -e native
```

Python simulator and tests (Python 3, standard library only):

```bash
python tools/modbus_simulator.py --help
python -m unittest discover -s tests -v
```

## Hardware integration

Connect ESP32 UART2 TX/RX to the transceiver DI/RO pins, and GPIO 4 to the transceiver DE and active-low RE control input (if combined as documented by the module). Connect A/B to the RS-485 bus with appropriate termination and biasing according to the network topology. Do not connect RS-485 A/B directly to ESP32 GPIO pins.

See [docs/wiring.md](docs/wiring.md) and [docs/protocol.md](docs/protocol.md).

## Validation status

The protocol core is designed for native tests and host simulation. CI can verify compilation and software behavior; it cannot verify cable termination, electrical noise immunity, transceiver compatibility, or interoperability with a physical PLC/Modbus master. Those require bench testing.

## License

No open-source license has been selected. All rights reserved by default.
