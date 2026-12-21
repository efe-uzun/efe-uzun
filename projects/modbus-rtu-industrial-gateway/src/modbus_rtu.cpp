#include "modbus_rtu.h"

namespace modbus {
namespace {

uint16_t readU16(const uint8_t* data) {
  return static_cast<uint16_t>((static_cast<uint16_t>(data[0]) << 8) | data[1]);
}

void writeU16(uint8_t* data, uint16_t value) {
  data[0] = static_cast<uint8_t>(value >> 8);
  data[1] = static_cast<uint8_t>(value & 0xFF);
}

size_t appendCrc(uint8_t* frame, size_t length, size_t capacity) {
  if (length + 2 > capacity) return 0;
  const uint16_t crc = crc16(frame, length);
  frame[length] = static_cast<uint8_t>(crc & 0xFF);
  frame[length + 1] = static_cast<uint8_t>(crc >> 8);
  return length + 2;
}

size_t exceptionResponse(uint8_t unit, uint8_t function, uint8_t code,
                         uint8_t* response, size_t capacity) {
  if (capacity < 5) return 0;
  response[0] = unit;
  response[1] = static_cast<uint8_t>(function | 0x80);
  response[2] = code;
  return appendCrc(response, 3, capacity);
}

}  // namespace

uint16_t crc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < length; ++i) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; ++bit) {
      crc = (crc & 1) ? static_cast<uint16_t>((crc >> 1) ^ 0xA001)
                      : static_cast<uint16_t>(crc >> 1);
    }
  }
  return crc;
}

bool crcIsValid(const uint8_t* frame, size_t length) {
  if (frame == NULL || length < 4) return false;
  const uint16_t expected = crc16(frame, length - 2);
  return frame[length - 2] == static_cast<uint8_t>(expected & 0xFF) &&
         frame[length - 1] == static_cast<uint8_t>(expected >> 8);
}

RegisterBank::RegisterBank() {
  for (size_t i = 0; i < kMaxRegisters; ++i) {
    input_[i] = 0;
    holding_[i] = 0;
  }
  holding_[0] = 1000;  // Default sampling interval in milliseconds.
  holding_[1] = 0;     // Normal operating mode.
}

bool RegisterBank::readInput(uint16_t address, uint16_t* value) const {
  if (value == NULL || address >= kMaxRegisters) return false;
  *value = input_[address];
  return true;
}

bool RegisterBank::readHolding(uint16_t address, uint16_t* value) const {
  if (value == NULL || address >= kMaxRegisters) return false;
  *value = holding_[address];
  return true;
}

bool RegisterBank::writeHolding(uint16_t address, uint16_t value) {
  if (address >= kMaxRegisters) return false;
  if (address == 0 && (value < 100 || value > 60000)) return false;
  if (address == 1 && value > 1) return false;
  holding_[address] = value;
  return true;
}

bool RegisterBank::writeHoldingRange(uint16_t start, const uint16_t* values,
                                     uint16_t count) {
  if (values == NULL || count == 0 ||
      static_cast<uint32_t>(start) + count > kMaxRegisters) return false;
  for (uint16_t i = 0; i < count; ++i) {
    const uint16_t address = static_cast<uint16_t>(start + i);
    if ((address == 0 && (values[i] < 100 || values[i] > 60000)) ||
        (address == 1 && values[i] > 1)) return false;
  }
  for (uint16_t i = 0; i < count; ++i) holding_[start + i] = values[i];
  return true;
}

void RegisterBank::setInput(uint16_t address, uint16_t value) {
  if (address < kMaxRegisters) input_[address] = value;
}

uint16_t RegisterBank::input(uint16_t address) const {
  return address < kMaxRegisters ? input_[address] : 0;
}

uint16_t RegisterBank::holding(uint16_t address) const {
  return address < kMaxRegisters ? holding_[address] : 0;
}

size_t processRequest(const uint8_t* request, size_t length,
                      uint8_t unitId, RegisterBank& registers,
                      uint8_t* response, size_t capacity) {
  if (request == NULL || response == NULL || length < 8 ||
      length > kMaxFrameSize || !crcIsValid(request, length) ||
      request[0] != unitId) return 0;

  const uint8_t function = request[1];
  const uint16_t start = readU16(request + 2);

  if (function == 0x03 || function == 0x04) {
    if (length != 8) return 0;
    const uint16_t quantity = readU16(request + 4);
    if (quantity == 0 || quantity > 125 ||
        static_cast<uint32_t>(start) + quantity > kMaxRegisters) {
      return exceptionResponse(unitId, function, kExceptionIllegalAddress,
                               response, capacity);
    }
    const size_t responseLength = 3 + static_cast<size_t>(quantity) * 2;
    if (capacity < responseLength + 2) return 0;
    response[0] = unitId;
    response[1] = function;
    response[2] = static_cast<uint8_t>(quantity * 2);
    for (uint16_t i = 0; i < quantity; ++i) {
      const uint16_t value = function == 0x03
          ? registers.holding(static_cast<uint16_t>(start + i))
          : registers.input(static_cast<uint16_t>(start + i));
      writeU16(response + 3 + i * 2, value);
    }
    return appendCrc(response, responseLength, capacity);
  }

  if (function == 0x06) {
    if (length != 8) return 0;
    const uint16_t value = readU16(request + 4);
    if (start >= kMaxRegisters) {
      return exceptionResponse(unitId, function, kExceptionIllegalAddress,
                               response, capacity);
    }
    if (!registers.writeHolding(start, value)) {
      return exceptionResponse(unitId, function, kExceptionIllegalValue,
                               response, capacity);
    }
    for (size_t i = 0; i < 6; ++i) response[i] = request[i];
    return appendCrc(response, 6, capacity);
  }

  if (function == 0x10) {
    if (length < 9) return 0;
    const uint16_t quantity = readU16(request + 4);
    const uint8_t byteCount = request[6];
    if (quantity == 0 || quantity > 123 || byteCount != quantity * 2 ||
        length != static_cast<size_t>(9 + byteCount)) return 0;
    if (static_cast<uint32_t>(start) + quantity > kMaxRegisters) {
      return exceptionResponse(unitId, function, kExceptionIllegalAddress,
                               response, capacity);
    }
    uint16_t values[123];
    for (uint16_t i = 0; i < quantity; ++i)
      values[i] = readU16(request + 7 + i * 2);
    if (!registers.writeHoldingRange(start, values, quantity)) {
      return exceptionResponse(unitId, function, kExceptionIllegalValue,
                               response, capacity);
    }
    if (capacity < 8) return 0;
    response[0] = unitId;
    response[1] = function;
    writeU16(response + 2, start);
    writeU16(response + 4, quantity);
    return appendCrc(response, 6, capacity);
  }

  return exceptionResponse(unitId, function, kExceptionIllegalFunction,
                           response, capacity);
}

}  // namespace modbus
