#include <Arduino.h>

#include "tester_core.h"

namespace {

struct TestPin {
  const char *name;
  uint32_t pin;
  bool analog;
};

constexpr TestPin kPins[] = {
    {"D0", PA0, true},
    {"D1", PA1, true},
    {"D2", PA4, true},
    {"D3", PA5, true},
    {"D4", PA6, true},
    {"D5", PA7, true},
    {"D6", PB0, true},
    {"D7", PB1, true},
    {"D8", PB10, false},
    {"D9", PB11, false},
};

constexpr uint32_t kRs485DePin = PA8;
uint32_t rs485Baud = 115200;
HardwareSerial CommandSerial(PA3, PA2);
HardwareSerial Rs485Serial(PA10, PA9);

char inputLine[180];
std::size_t inputLength = 0;
uint8_t rxBuffer[256];
std::size_t rxLength = 0;

void captureRs485() {
  while (Rs485Serial.available() > 0 && rxLength < sizeof(rxBuffer)) {
    rxBuffer[rxLength++] = static_cast<uint8_t>(Rs485Serial.read());
  }
}

void sendError(const char *message) {
  CommandSerial.print("ERR ");
  CommandSerial.println(message);
}

void sendPinPrefix(const char *commandName, int pin) {
  CommandSerial.print("OK ");
  CommandSerial.print(commandName);
  CommandSerial.print(' ');
  CommandSerial.print(kPins[pin].name);
  CommandSerial.print(' ');
}

void configureRs485Baud(uint32_t baud) {
  Rs485Serial.end();
  Rs485Serial.begin(baud);
  rxLength = 0;
  rs485Baud = baud;
}

void handleCommand(const tester::Command &command) {
  switch (command.type) {
    case tester::CommandType::Ping:
      CommandSerial.println("OK PONG");
      break;

    case tester::CommandType::PinMode:
      if (command.pinMode == tester::PinModeValue::Input) {
        pinMode(kPins[command.pin].pin, INPUT);
      } else if (command.pinMode == tester::PinModeValue::InputPullup) {
        pinMode(kPins[command.pin].pin, INPUT_PULLUP);
      } else {
        pinMode(kPins[command.pin].pin, OUTPUT);
      }
      sendPinPrefix("PINMODE", command.pin);
      CommandSerial.println(tester::pinModeName(command.pinMode));
      break;

    case tester::CommandType::DigitalWrite:
      digitalWrite(kPins[command.pin].pin, command.value ? HIGH : LOW);
      sendPinPrefix("DWRITE", command.pin);
      CommandSerial.println(command.value);
      break;

    case tester::CommandType::DigitalRead:
      sendPinPrefix("DREAD", command.pin);
      CommandSerial.println(digitalRead(kPins[command.pin].pin) ? 1 : 0);
      break;

    case tester::CommandType::AnalogRead:
      if (!kPins[command.pin].analog) {
        sendError("pin is not analog-capable");
        break;
      }
      sendPinPrefix("AREAD", command.pin);
      CommandSerial.println(analogRead(kPins[command.pin].pin));
      break;

    case tester::CommandType::Rs485SendHex:
      digitalWrite(kRs485DePin, HIGH);
      delayMicroseconds(20);
      for (std::size_t index = 0; index < command.byteCount; ++index) {
        Rs485Serial.write(command.bytes[index]);
      }
      Rs485Serial.flush();
      delayMicroseconds(20);
      digitalWrite(kRs485DePin, LOW);
      CommandSerial.print("OK RS485 SENT ");
      CommandSerial.println(command.byteCount);
      break;

    case tester::CommandType::Rs485Read: {
      char hex[sizeof(rxBuffer) * 2 + 1];
      captureRs485();
      tester::bytesToHex(rxBuffer, rxLength, hex, sizeof(hex));
      rxLength = 0;
      CommandSerial.print("OK RS485 RXHEX ");
      CommandSerial.println(hex);
      break;
    }

    case tester::CommandType::Rs485Baud:
      configureRs485Baud(static_cast<uint32_t>(command.value));
      CommandSerial.print("OK RS485 BAUD ");
      CommandSerial.println(rs485Baud);
      break;
  }
}

void processLine(const char *line) {
  const tester::ParseResult result = tester::parseCommand(line);
  if (!result.ok) {
    sendError(result.error);
    return;
  }
  handleCommand(result.command);
}

}  // namespace

void setup() {
  pinMode(kRs485DePin, OUTPUT);
  digitalWrite(kRs485DePin, LOW);

  CommandSerial.begin(115200);
  configureRs485Baud(rs485Baud);
  analogReadResolution(12);

  CommandSerial.println("OK STM32F103_RS485_TESTER READY");
}

void loop() {
  captureRs485();

  while (CommandSerial.available() > 0) {
    const char c = static_cast<char>(CommandSerial.read());
    if (c == '\n' || c == '\r') {
      if (inputLength > 0) {
        inputLine[inputLength] = '\0';
        processLine(inputLine);
        inputLength = 0;
      }
    } else if (inputLength < sizeof(inputLine) - 1) {
      inputLine[inputLength++] = c;
    } else {
      inputLength = 0;
      sendError("command too long");
    }
  }
}
