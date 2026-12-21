#pragma once

#include <stddef.h>
#include <stdint.h>

namespace modbus {

static const uint8_t kExceptionIllegalFunction = 0x01;
static const uint8_t kExceptionIllegalAddress = 0x02;
static const uint8_t kExceptionIllegalValue = 0x03;
static const size_t kMaxRegisters = 64;
static const size_t kMaxFrameSize = 256;

uint16_t crc16(const uint8_t* data, size_t length);
bool crcIsValid(const uint8_t* frame, size_t length);

class RegisterBank {
 public:
  RegisterBank();

  bool readInput(uint16_t address, uint16_t* value) const;
  bool readHolding(uint16_t address, uint16_t* value) const;
  bool writeHolding(uint16_t address, uint16_t value);
  bool writeHoldingRange(uint16_t start, const uint16_t* values, uint16_t count);

  void setInput(uint16_t address, uint16_t value);
  uint16_t input(uint16_t address) const;
  uint16_t holding(uint16_t address) const;

 private:
  uint16_t input_[kMaxRegisters];
  uint16_t holding_[kMaxRegisters];
};

// Processes one complete RTU request (including its CRC). Returns response
// byte count, or zero when the frame is malformed or addressed to another unit.
size_t processRequest(const uint8_t* request, size_t requestLength,
                      uint8_t unitId, RegisterBank& registers,
                      uint8_t* response, size_t responseCapacity);

}  // namespace modbus
