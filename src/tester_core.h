#pragma once

#include <cstddef>
#include <cstdint>

namespace tester {

constexpr std::size_t kMaxRs485Payload = 128;

enum class CommandType {
  Ping,
  PinMode,
  DigitalWrite,
  DigitalRead,
  AnalogRead,
  Rs485SendHex,
  Rs485Read,
  Rs485Baud,
};

enum class PinModeValue {
  Input,
  InputPullup,
  Output,
};

struct Command {
  CommandType type = CommandType::Ping;
  PinModeValue pinMode = PinModeValue::Input;
  int pin = -1;
  int value = 0;
  uint8_t bytes[kMaxRs485Payload] = {};
  std::size_t byteCount = 0;
};

struct ParseResult {
  bool ok = false;
  Command command;
  const char *error = "";
};

ParseResult parseCommand(const char *line);
const char *pinModeName(PinModeValue mode);
bool parseLogicalPin(const char *token, bool requireAnalog, int &pinIndex);
bool isSupportedBaudRate(uint32_t baud);
std::size_t bytesToHex(const uint8_t *bytes, std::size_t length, char *output, std::size_t outputSize);

}  // namespace tester
