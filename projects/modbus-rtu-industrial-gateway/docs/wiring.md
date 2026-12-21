# ESP32 and RS-485 wiring

## Logic-side connections

| ESP32 | RS-485 transceiver |
|---|---|
| GPIO 17 (TX2) | DI |
| GPIO 16 (RX2) | RO |
| GPIO 4 | DE and active-low RE (if combined) |
| 3V3 or module-rated supply | VCC |
| GND | GND |

Use a transceiver whose logic supply and input thresholds are compatible with the ESP32's 3.3 V GPIO. Some breakout boards require 5 V power but may not be 3.3 V logic-safe; verify the exact module datasheet.

## Bus side

Connect transceiver A and B to the corresponding differential pair on the RS-485 network. A/B naming conventions vary between manufacturers, so check the datasheet and verify polarity during commissioning.

Use termination at the two physical ends of the bus when required by cable length and data rate. Biasing should be provided at one appropriate location in accordance with the transceiver and network design. Avoid multiple unintended termination or bias networks.

## Safety and commissioning

- Do not connect A/B to ESP32 GPIO pins.
- Do not hot-wire an energized industrial bus.
- Use galvanic isolation where ground-potential differences, surge exposure, or installation rules require it.
- Start with a short cable and one master/one slave.
- Confirm baud rate, parity, stop bits, unit ID, and register addressing on both devices.
- This demo uses 9600 baud, 8N1, unit ID 1.
