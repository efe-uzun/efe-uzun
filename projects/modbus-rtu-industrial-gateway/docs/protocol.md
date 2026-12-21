# Modbus RTU protocol and register map

## Supported function codes

| Function | Name | Behavior |
|---:|---|---|
| 0x03 | Read Holding Registers | Reads writable configuration registers |
| 0x04 | Read Input Registers | Reads telemetry registers |
| 0x06 | Write Single Register | Updates one configuration register |
| 0x10 | Write Multiple Registers | Validates and updates a contiguous range |

Unsupported function codes receive exception 0x01. Invalid register addresses receive 0x02. Invalid configuration values receive 0x03. Frames with a bad CRC, wrong unit ID, or malformed length are silently discarded.

## Register address convention

The implementation uses zero-based protocol addresses. Some client software displays 4xxxx/3xxxx reference notation; consult its documentation to translate the displayed reference into the zero-based address used in the RTU PDU.

## CRC

CRC-16/Modbus starts at 0xFFFF and uses polynomial 0xA001. The low CRC byte is transmitted first, followed by the high byte.

## Timing

RTU frames are delimited by an inter-frame silence. The ESP32 adapter uses a conservative 4 ms idle interval for its default 9600 baud configuration. For other baud rates, review the Modbus serial-line timing requirements and adjust the framing logic accordingly.

The current adapter is a compact demonstrator. A production implementation should derive t1.5/t3.5 timing from baud rate and character format, handle UART overflow explicitly, and be validated against the target master and transceiver.
