#include <unity.h>
#include "modbus_rtu.h"

static size_t makeRequest(uint8_t* frame, uint8_t unit, uint8_t function,
                          uint16_t address, uint16_t value) {
  frame[0] = unit;
  frame[1] = function;
  frame[2] = static_cast<uint8_t>(address >> 8);
  frame[3] = static_cast<uint8_t>(address);
  frame[4] = static_cast<uint8_t>(value >> 8);
  frame[5] = static_cast<uint8_t>(value);
  const uint16_t crc = modbus::crc16(frame, 6);
  frame[6] = static_cast<uint8_t>(crc);
  frame[7] = static_cast<uint8_t>(crc >> 8);
  return 8;
}

void test_crc_known_vector() {
  const uint8_t data[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x0A};
  TEST_ASSERT_EQUAL_HEX16(0xCDC5, modbus::crc16(data, sizeof(data)));
}

void test_crc_validation_rejects_corruption() {
  uint8_t frame[8];
  makeRequest(frame, 1, 0x03, 0, 1);
  TEST_ASSERT_TRUE(modbus::crcIsValid(frame, sizeof(frame)));
  frame[3] ^= 0x01;
  TEST_ASSERT_FALSE(modbus::crcIsValid(frame, sizeof(frame)));
}

void test_read_holding_register_response() {
  modbus::RegisterBank bank;
  uint8_t request[8], response[32];
  makeRequest(request, 1, 0x03, 0, 1);
  const size_t length = modbus::processRequest(
      request, sizeof(request), 1, bank, response, sizeof(response));
  TEST_ASSERT_EQUAL_UINT(7, length);
  TEST_ASSERT_EQUAL_HEX8(1, response[0]);
  TEST_ASSERT_EQUAL_HEX8(0x03, response[1]);
  TEST_ASSERT_EQUAL_HEX8(2, response[2]);
  TEST_ASSERT_EQUAL_HEX8(0x03, response[3]);
  TEST_ASSERT_EQUAL_HEX8(0xE8, response[4]);  // Default interval 1000 ms.
  TEST_ASSERT_TRUE(modbus::crcIsValid(response, length));
}

void test_wrong_unit_is_ignored() {
  modbus::RegisterBank bank;
  uint8_t request[8], response[32];
  makeRequest(request, 2, 0x03, 0, 1);
  TEST_ASSERT_EQUAL_UINT(0, modbus::processRequest(
      request, sizeof(request), 1, bank, response, sizeof(response)));
}

void test_single_write_updates_register_and_echoes_request() {
  modbus::RegisterBank bank;
  uint8_t request[8], response[32];
  makeRequest(request, 1, 0x06, 1, 1);
  const size_t length = modbus::processRequest(
      request, sizeof(request), 1, bank, response, sizeof(response));
  TEST_ASSERT_EQUAL_UINT(8, length);
  TEST_ASSERT_EQUAL_UINT16(1, bank.holding(1));
  TEST_ASSERT_EQUAL_UINT8(0x06, response[1]);
  TEST_ASSERT_TRUE(modbus::crcIsValid(response, length));
}

void test_invalid_value_returns_exception() {
  modbus::RegisterBank bank;
  uint8_t request[8], response[32];
  makeRequest(request, 1, 0x06, 1, 5);
  const size_t length = modbus::processRequest(
      request, sizeof(request), 1, bank, response, sizeof(response));
  TEST_ASSERT_EQUAL_UINT(5, length);
  TEST_ASSERT_EQUAL_HEX8(0x86, response[1]);
  TEST_ASSERT_EQUAL_HEX8(modbus::kExceptionIllegalValue, response[2]);
}

void test_out_of_range_read_returns_exception() {
  modbus::RegisterBank bank;
  uint8_t request[8], response[32];
  makeRequest(request, 1, 0x03, 64, 1);
  const size_t length = modbus::processRequest(
      request, sizeof(request), 1, bank, response, sizeof(response));
  TEST_ASSERT_EQUAL_UINT(5, length);
  TEST_ASSERT_EQUAL_HEX8(0x83, response[1]);
  TEST_ASSERT_EQUAL_HEX8(modbus::kExceptionIllegalAddress, response[2]);
}

void test_multi_register_write_is_atomic_on_validation_error() {
  modbus::RegisterBank bank;
  const uint16_t values[] = {2000, 5};
  TEST_ASSERT_FALSE(bank.writeHoldingRange(0, values, 2));
  TEST_ASSERT_EQUAL_UINT16(1000, bank.holding(0));
  TEST_ASSERT_EQUAL_UINT16(0, bank.holding(1));
}

void setup() {
  UNITY_BEGIN();
  RUN_TEST(test_crc_known_vector);
  RUN_TEST(test_crc_validation_rejects_corruption);
  RUN_TEST(test_read_holding_register_response);
  RUN_TEST(test_wrong_unit_is_ignored);
  RUN_TEST(test_single_write_updates_register_and_echoes_request);
  RUN_TEST(test_invalid_value_returns_exception);
  RUN_TEST(test_out_of_range_read_returns_exception);
  RUN_TEST(test_multi_register_write_is_atomic_on_validation_error);
  UNITY_END();
}

void loop() {}
