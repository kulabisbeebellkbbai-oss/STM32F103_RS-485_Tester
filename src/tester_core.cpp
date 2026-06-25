#include "tester_core.h"

#include <cctype>
#include <cstring>

namespace tester {
namespace {

constexpr std::size_t kMaxTokens = 4;
constexpr std::size_t kMaxLine = 180;

bool equalsIgnoreCase(const char *left, const char *right) {
  while (*left != '\0' && *right != '\0') {
    if (std::toupper(static_cast<unsigned char>(*left)) !=
        std::toupper(static_cast<unsigned char>(*right))) {
      return false;
    }
    ++left;
    ++right;
  }
  return *left == '\0' && *right == '\0';
}

ParseResult err(const char *message) {
  ParseResult result;
  result.error = message;
  return result;
}

ParseResult ok(const Command &command) {
  ParseResult result;
  result.ok = true;
  result.command = command;
  return result;
}

std::size_t tokenize(const char *line, char *buffer, std::size_t bufferSize, char *tokens[], std::size_t maxTokens) {
  if (line == nullptr || bufferSize == 0) {
    return 0;
  }

  std::strncpy(buffer, line, bufferSize - 1);
  buffer[bufferSize - 1] = '\0';

  std::size_t count = 0;
  char *cursor = buffer;
  while (*cursor != '\0' && count < maxTokens) {
    while (*cursor != '\0' && std::isspace(static_cast<unsigned char>(*cursor))) {
      *cursor = '\0';
      ++cursor;
    }
    if (*cursor == '\0') {
      break;
    }
    tokens[count++] = cursor;
    while (*cursor != '\0' && !std::isspace(static_cast<unsigned char>(*cursor))) {
      ++cursor;
    }
  }

  while (*cursor != '\0') {
    if (!std::isspace(static_cast<unsigned char>(*cursor))) {
      return maxTokens + 1;
    }
    ++cursor;
  }

  return count;
}

bool parseBitValue(const char *token, int &value) {
  if (equalsIgnoreCase(token, "1") || equalsIgnoreCase(token, "HIGH")) {
    value = 1;
    return true;
  }
  if (equalsIgnoreCase(token, "0") || equalsIgnoreCase(token, "LOW")) {
    value = 0;
    return true;
  }
  return false;
}

int hexNibble(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}

bool parseHexBytes(const char *token, uint8_t *bytes, std::size_t &byteCount) {
  const std::size_t hexLength = std::strlen(token);
  if (hexLength == 0 || hexLength % 2 != 0 || hexLength / 2 > kMaxRs485Payload) {
    return false;
  }

  byteCount = 0;
  for (std::size_t index = 0; index < hexLength; index += 2) {
    const int high = hexNibble(token[index]);
    const int low = hexNibble(token[index + 1]);
    if (high < 0 || low < 0) {
      byteCount = 0;
      return false;
    }
    bytes[byteCount++] = static_cast<uint8_t>((high << 4) | low);
  }
  return true;
}

bool parseUnsigned(const char *token, uint32_t &value) {
  if (token == nullptr || token[0] == '\0') {
    return false;
  }

  uint32_t parsed = 0;
  for (std::size_t index = 0; token[index] != '\0'; ++index) {
    if (!std::isdigit(static_cast<unsigned char>(token[index]))) {
      return false;
    }
    const uint32_t digit = static_cast<uint32_t>(token[index] - '0');
    if (parsed > (UINT32_MAX - digit) / 10U) {
      return false;
    }
    parsed = parsed * 10U + digit;
  }

  value = parsed;
  return true;
}

}  // namespace

const char *pinModeName(PinModeValue mode) {
  switch (mode) {
    case PinModeValue::Input:
      return "INPUT";
    case PinModeValue::InputPullup:
      return "INPUT_PULLUP";
    case PinModeValue::Output:
      return "OUTPUT";
  }
  return "INPUT";
}

bool parseLogicalPin(const char *token, bool requireAnalog, int &pinIndex) {
  if (token == nullptr || token[0] == '\0' || token[1] == '\0') {
    return false;
  }

  const char prefix = static_cast<char>(std::toupper(static_cast<unsigned char>(token[0])));
  if (prefix != 'D' && prefix != 'A') {
    return false;
  }

  int value = 0;
  for (std::size_t index = 1; token[index] != '\0'; ++index) {
    if (!std::isdigit(static_cast<unsigned char>(token[index]))) {
      return false;
    }
    value = value * 10 + (token[index] - '0');
  }

  if (prefix == 'A') {
    if (value > 7) {
      return false;
    }
    pinIndex = value;
    return true;
  }

  if (requireAnalog && value > 7) {
    return false;
  }
  if (value > 9) {
    return false;
  }
  pinIndex = value;
  return true;
}

bool isSupportedBaudRate(uint32_t baud) {
  switch (baud) {
    case 1200:
    case 2400:
    case 4800:
    case 9600:
    case 19200:
    case 38400:
    case 57600:
    case 115200:
    case 230400:
      return true;
    default:
      return false;
  }
}

std::size_t bytesToHex(const uint8_t *bytes, std::size_t length, char *output, std::size_t outputSize) {
  constexpr char digits[] = "0123456789ABCDEF";
  if (outputSize == 0) {
    return 0;
  }

  const std::size_t required = length * 2 + 1;
  if (outputSize < required) {
    output[0] = '\0';
    return 0;
  }

  for (std::size_t index = 0; index < length; ++index) {
    output[index * 2] = digits[(bytes[index] >> 4) & 0x0F];
    output[index * 2 + 1] = digits[bytes[index] & 0x0F];
  }
  output[length * 2] = '\0';
  return length * 2;
}

ParseResult parseCommand(const char *line) {
  char buffer[kMaxLine];
  char *tokens[kMaxTokens] = {};
  const std::size_t tokenCount = tokenize(line, buffer, sizeof(buffer), tokens, kMaxTokens);

  if (tokenCount == 0) {
    return err("empty command");
  }
  if (tokenCount > kMaxTokens) {
    return err("too many arguments");
  }

  Command command;

  if (equalsIgnoreCase(tokens[0], "PING")) {
    if (tokenCount != 1) {
      return err("PING takes no arguments");
    }
    command.type = CommandType::Ping;
    return ok(command);
  }

  if (equalsIgnoreCase(tokens[0], "PINMODE")) {
    if (tokenCount != 3) {
      return err("PINMODE requires <pin> <mode>");
    }
    if (!parseLogicalPin(tokens[1], false, command.pin)) {
      return err("invalid pin");
    }
    if (equalsIgnoreCase(tokens[2], "INPUT")) {
      command.pinMode = PinModeValue::Input;
    } else if (equalsIgnoreCase(tokens[2], "INPUT_PULLUP")) {
      command.pinMode = PinModeValue::InputPullup;
    } else if (equalsIgnoreCase(tokens[2], "OUTPUT")) {
      command.pinMode = PinModeValue::Output;
    } else {
      return err("invalid pin mode");
    }
    command.type = CommandType::PinMode;
    return ok(command);
  }

  if (equalsIgnoreCase(tokens[0], "DWRITE")) {
    if (tokenCount != 3) {
      return err("DWRITE requires <pin> <0|1>");
    }
    if (!parseLogicalPin(tokens[1], false, command.pin)) {
      return err("invalid pin");
    }
    if (!parseBitValue(tokens[2], command.value)) {
      return err("invalid digital value");
    }
    command.type = CommandType::DigitalWrite;
    return ok(command);
  }

  if (equalsIgnoreCase(tokens[0], "DREAD")) {
    if (tokenCount != 2) {
      return err("DREAD requires <pin>");
    }
    if (!parseLogicalPin(tokens[1], false, command.pin)) {
      return err("invalid pin");
    }
    command.type = CommandType::DigitalRead;
    return ok(command);
  }

  if (equalsIgnoreCase(tokens[0], "AREAD")) {
    if (tokenCount != 2) {
      return err("AREAD requires <pin>");
    }
    if (!parseLogicalPin(tokens[1], true, command.pin)) {
      return err("invalid analog pin");
    }
    command.type = CommandType::AnalogRead;
    return ok(command);
  }

  if (equalsIgnoreCase(tokens[0], "RS485")) {
    if (tokenCount < 2) {
      return err("RS485 requires a subcommand");
    }
    if (equalsIgnoreCase(tokens[1], "READ")) {
      if (tokenCount != 2) {
        return err("RS485 READ takes no arguments");
      }
      command.type = CommandType::Rs485Read;
      return ok(command);
    }
    if (equalsIgnoreCase(tokens[1], "SENDHEX")) {
      if (tokenCount != 3) {
        return err("RS485 SENDHEX requires <hex>");
      }
      if (!parseHexBytes(tokens[2], command.bytes, command.byteCount)) {
        return err("invalid hex payload");
      }
      command.type = CommandType::Rs485SendHex;
      return ok(command);
    }
    if (equalsIgnoreCase(tokens[1], "BAUD")) {
      if (tokenCount != 3) {
        return err("RS485 BAUD requires <baud>");
      }
      uint32_t baud = 0;
      if (!parseUnsigned(tokens[2], baud) || !isSupportedBaudRate(baud)) {
        return err("unsupported RS485 baud");
      }
      command.type = CommandType::Rs485Baud;
      command.value = static_cast<int>(baud);
      return ok(command);
    }
    return err("invalid RS485 subcommand");
  }

  return err("unknown command");
}

}  // namespace tester
