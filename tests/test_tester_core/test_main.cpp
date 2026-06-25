#include <unity.h>

#include "tester_core.h"

void test_parses_ping() {
  const tester::ParseResult result = tester::parseCommand(" PING\r\n");
  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_EQUAL(static_cast<int>(tester::CommandType::Ping), static_cast<int>(result.command.type));
}

void test_parses_pin_mode() {
  const tester::ParseResult result = tester::parseCommand("pinmode d0 input_pullup");
  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_EQUAL(static_cast<int>(tester::CommandType::PinMode), static_cast<int>(result.command.type));
  TEST_ASSERT_EQUAL(0, result.command.pin);
  TEST_ASSERT_EQUAL(static_cast<int>(tester::PinModeValue::InputPullup), static_cast<int>(result.command.pinMode));
}

void test_parses_digital_write_aliases() {
  const tester::ParseResult result = tester::parseCommand("dwrite d9 HIGH");
  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_EQUAL(static_cast<int>(tester::CommandType::DigitalWrite), static_cast<int>(result.command.type));
  TEST_ASSERT_EQUAL(9, result.command.pin);
  TEST_ASSERT_EQUAL(1, result.command.value);
}

void test_rejects_digital_pin_for_analog_read() {
  const tester::ParseResult result = tester::parseCommand("AREAD D9");
  TEST_ASSERT_FALSE(result.ok);
  TEST_ASSERT_EQUAL_STRING("invalid analog pin", result.error);
}

void test_parses_rs485_hex_payload() {
  const tester::ParseResult result = tester::parseCommand("RS485 SENDHEX 010300000002C40B");
  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_EQUAL(static_cast<int>(tester::CommandType::Rs485SendHex), static_cast<int>(result.command.type));
  TEST_ASSERT_EQUAL(8, result.command.byteCount);
  TEST_ASSERT_EQUAL_HEX8(0x01, result.command.bytes[0]);
  TEST_ASSERT_EQUAL_HEX8(0x0B, result.command.bytes[7]);
}

void test_rejects_bad_hex_payload() {
  const tester::ParseResult result = tester::parseCommand("RS485 SENDHEX 123");
  TEST_ASSERT_FALSE(result.ok);
  TEST_ASSERT_EQUAL_STRING("invalid hex payload", result.error);
}

void test_parses_rs485_baud() {
  const tester::ParseResult result = tester::parseCommand("rs485 baud 38400");
  TEST_ASSERT_TRUE(result.ok);
  TEST_ASSERT_EQUAL(static_cast<int>(tester::CommandType::Rs485Baud), static_cast<int>(result.command.type));
  TEST_ASSERT_EQUAL(38400, result.command.value);
}

void test_rejects_unsupported_rs485_baud() {
  const tester::ParseResult result = tester::parseCommand("RS485 BAUD 12345");
  TEST_ASSERT_FALSE(result.ok);
  TEST_ASSERT_EQUAL_STRING("unsupported RS485 baud", result.error);
}

void test_formats_hex_uppercase() {
  const uint8_t bytes[] = {0x00, 0x01, 0xA5, 0xFF};
  char hex[9];
  const std::size_t written = tester::bytesToHex(bytes, sizeof(bytes), hex, sizeof(hex));
  TEST_ASSERT_EQUAL(8, written);
  TEST_ASSERT_EQUAL_STRING("0001A5FF", hex);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_parses_ping);
  RUN_TEST(test_parses_pin_mode);
  RUN_TEST(test_parses_digital_write_aliases);
  RUN_TEST(test_rejects_digital_pin_for_analog_read);
  RUN_TEST(test_parses_rs485_hex_payload);
  RUN_TEST(test_rejects_bad_hex_payload);
  RUN_TEST(test_parses_rs485_baud);
  RUN_TEST(test_rejects_unsupported_rs485_baud);
  RUN_TEST(test_formats_hex_uppercase);
  return UNITY_END();
}
