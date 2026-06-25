#include <cstddef>
#include <cstdint>
#include <cstring>

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/cm3/scb.h>
#include <libopencm3/stm32/adc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/usart.h>
#include <libopencm3/usb/cdc.h>
#include <libopencm3/usb/usbd.h>

#include "tester_core.h"

namespace {

constexpr uint8_t kEndpointOut = 0x01;
constexpr uint8_t kEndpointIn = 0x82;
constexpr uint8_t kEndpointNotify = 0x83;
constexpr uint32_t kRs485Usart = USART1;
constexpr uint32_t kRs485DePort = GPIOA;
constexpr uint16_t kRs485DePin = GPIO8;

struct TestPin {
  const char *name;
  uint32_t port;
  uint16_t pin;
  uint8_t adcChannel;
  bool analog;
};

constexpr TestPin kPins[] = {
    {"D0", GPIOA, GPIO0, 0, true},
    {"D1", GPIOA, GPIO1, 1, true},
    {"D2", GPIOA, GPIO4, 4, true},
    {"D3", GPIOA, GPIO5, 5, true},
    {"D4", GPIOA, GPIO6, 6, true},
    {"D5", GPIOA, GPIO7, 7, true},
    {"D6", GPIOB, GPIO0, 8, true},
    {"D7", GPIOB, GPIO1, 9, true},
    {"D8", GPIOB, GPIO10, 0, false},
    {"D9", GPIOB, GPIO11, 0, false},
};

struct UsbCdcConfig {
  usb_config_descriptor config;
  usb_interface interfaces[2];
  usb_iface_assoc_descriptor cdc_iad;
  usb_interface_descriptor comm_iface;
  usb_cdc_header_descriptor cdc_header;
  usb_cdc_call_management_descriptor cdc_call_mgmt;
  usb_cdc_acm_descriptor cdc_acm;
  usb_cdc_union_descriptor cdc_union;
  usb_endpoint_descriptor comm_endp;
  usb_interface_descriptor data_iface;
  usb_endpoint_descriptor data_endp[2];
};

const usb_device_descriptor kDeviceDescriptor = {
    .bLength = USB_DT_DEVICE_SIZE,
    .bDescriptorType = USB_DT_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = USB_CLASS_CDC,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = 64,
    .idVendor = 0x1209,
    .idProduct = 0x4851,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

const UsbCdcConfig kUsbConfig = {
    .config =
        {
            .bLength = USB_DT_CONFIGURATION_SIZE,
            .bDescriptorType = USB_DT_CONFIGURATION,
            .wTotalLength = sizeof(UsbCdcConfig),
            .bNumInterfaces = 2,
            .bConfigurationValue = 1,
            .iConfiguration = 0,
            .bmAttributes = 0x80,
            .bMaxPower = 0x32,
            .interface = kUsbConfig.interfaces,
        },
    .interfaces =
        {
            {
                .num_altsetting = 1,
                .iface_assoc = &kUsbConfig.cdc_iad,
                .altsetting = &kUsbConfig.comm_iface,
            },
            {
                .num_altsetting = 1,
                .altsetting = &kUsbConfig.data_iface,
            },
        },
    .cdc_iad =
        {
            .bLength = USB_DT_INTERFACE_ASSOCIATION_SIZE,
            .bDescriptorType = USB_DT_INTERFACE_ASSOCIATION,
            .bFirstInterface = 0,
            .bInterfaceCount = 2,
            .bFunctionClass = USB_CLASS_CDC,
            .bFunctionSubClass = USB_CDC_SUBCLASS_ACM,
            .bFunctionProtocol = USB_CDC_PROTOCOL_AT,
            .iFunction = 0,
        },
    .comm_iface =
        {
            .bLength = USB_DT_INTERFACE_SIZE,
            .bDescriptorType = USB_DT_INTERFACE,
            .bInterfaceNumber = 0,
            .bAlternateSetting = 0,
            .bNumEndpoints = 1,
            .bInterfaceClass = USB_CLASS_CDC,
            .bInterfaceSubClass = USB_CDC_SUBCLASS_ACM,
            .bInterfaceProtocol = USB_CDC_PROTOCOL_AT,
            .iInterface = 0,
            .endpoint = &kUsbConfig.comm_endp,
            .extra = &kUsbConfig.cdc_header,
            .extralen = sizeof(kUsbConfig.cdc_header) + sizeof(kUsbConfig.cdc_call_mgmt) +
                        sizeof(kUsbConfig.cdc_acm) + sizeof(kUsbConfig.cdc_union),
        },
    .cdc_header =
        {
            .bFunctionLength = sizeof(usb_cdc_header_descriptor),
            .bDescriptorType = CS_INTERFACE,
            .bDescriptorSubtype = USB_CDC_TYPE_HEADER,
            .bcdCDC = 0x0110,
        },
    .cdc_call_mgmt =
        {
            .bFunctionLength = sizeof(usb_cdc_call_management_descriptor),
            .bDescriptorType = CS_INTERFACE,
            .bDescriptorSubtype = USB_CDC_TYPE_CALL_MANAGEMENT,
            .bmCapabilities = 0,
            .bDataInterface = 1,
        },
    .cdc_acm =
        {
            .bFunctionLength = sizeof(usb_cdc_acm_descriptor),
            .bDescriptorType = CS_INTERFACE,
            .bDescriptorSubtype = USB_CDC_TYPE_ACM,
            .bmCapabilities = 0,
        },
    .cdc_union =
        {
            .bFunctionLength = sizeof(usb_cdc_union_descriptor),
            .bDescriptorType = CS_INTERFACE,
            .bDescriptorSubtype = USB_CDC_TYPE_UNION,
            .bControlInterface = 0,
            .bSubordinateInterface0 = 1,
        },
    .comm_endp =
        {
            .bLength = USB_DT_ENDPOINT_SIZE,
            .bDescriptorType = USB_DT_ENDPOINT,
            .bEndpointAddress = kEndpointNotify,
            .bmAttributes = USB_ENDPOINT_ATTR_INTERRUPT,
            .wMaxPacketSize = 16,
            .bInterval = 255,
        },
    .data_iface =
        {
            .bLength = USB_DT_INTERFACE_SIZE,
            .bDescriptorType = USB_DT_INTERFACE,
            .bInterfaceNumber = 1,
            .bAlternateSetting = 0,
            .bNumEndpoints = 2,
            .bInterfaceClass = USB_CLASS_DATA,
            .bInterfaceSubClass = 0,
            .bInterfaceProtocol = 0,
            .iInterface = 0,
            .endpoint = kUsbConfig.data_endp,
        },
    .data_endp =
        {
            {
                .bLength = USB_DT_ENDPOINT_SIZE,
                .bDescriptorType = USB_DT_ENDPOINT,
                .bEndpointAddress = kEndpointOut,
                .bmAttributes = USB_ENDPOINT_ATTR_BULK,
                .wMaxPacketSize = 64,
                .bInterval = 1,
            },
            {
                .bLength = USB_DT_ENDPOINT_SIZE,
                .bDescriptorType = USB_DT_ENDPOINT,
                .bEndpointAddress = kEndpointIn,
                .bmAttributes = USB_ENDPOINT_ATTR_BULK,
                .wMaxPacketSize = 64,
                .bInterval = 1,
            },
        },
};

const char *const kUsbStrings[] = {
    "Codex",
    "STM32F103 RS485 Tester",
    "F103C6-0001",
};

uint8_t controlBuffer[128];
usbd_device *usbDevice = nullptr;
char inputLine[180];
std::size_t inputLength = 0;
uint8_t rxBuffer[256];
std::size_t rxLength = 0;
uint32_t rs485Baud = 115200;

usbd_request_return_codes usb_control_request(usbd_device *, usb_setup_data *req, uint8_t **buf, uint16_t *len,
                                             usbd_control_complete_callback *);

void delay_cycles(volatile uint32_t cycles) {
  while (cycles-- > 0) {
    __asm__("nop");
  }
}

void usb_write_text(const char *text) {
  while (*text != '\0') {
    uint16_t chunk = 0;
    while (text[chunk] != '\0' && chunk < 64) {
      ++chunk;
    }
    while (usbd_ep_write_packet(usbDevice, kEndpointIn, text, chunk) == 0) {
      usbd_poll(usbDevice);
    }
    text += chunk;
  }
}

void usb_write_line(const char *text) {
  usb_write_text(text);
  usb_write_text("\r\n");
}

void usb_write_uint(uint32_t value) {
  char buffer[11];
  char *cursor = &buffer[sizeof(buffer) - 1];
  *cursor = '\0';
  do {
    *--cursor = static_cast<char>('0' + (value % 10));
    value /= 10;
  } while (value > 0);
  usb_write_text(cursor);
}

void send_error(const char *message) {
  usb_write_text("ERR ");
  usb_write_line(message);
}

void send_pin_prefix(const char *commandName, int pin) {
  usb_write_text("OK ");
  usb_write_text(commandName);
  usb_write_text(" ");
  usb_write_text(kPins[pin].name);
  usb_write_text(" ");
}

void capture_rs485() {
  while ((USART_SR(kRs485Usart) & USART_SR_RXNE) != 0 && rxLength < sizeof(rxBuffer)) {
    rxBuffer[rxLength++] = static_cast<uint8_t>(usart_recv(kRs485Usart));
  }
}

void configure_rs485_baud(uint32_t baud) {
  usart_disable(kRs485Usart);
  usart_set_baudrate(kRs485Usart, baud);
  usart_set_databits(kRs485Usart, 8);
  usart_set_stopbits(kRs485Usart, USART_STOPBITS_1);
  usart_set_mode(kRs485Usart, USART_MODE_TX_RX);
  usart_set_parity(kRs485Usart, USART_PARITY_NONE);
  usart_set_flow_control(kRs485Usart, USART_FLOWCONTROL_NONE);
  usart_enable(kRs485Usart);
  rxLength = 0;
  rs485Baud = baud;
}

void set_pin_input(const TestPin &pin, bool pullup) {
  gpio_set_mode(pin.port, GPIO_MODE_INPUT, pullup ? GPIO_CNF_INPUT_PULL_UPDOWN : GPIO_CNF_INPUT_FLOAT, pin.pin);
  if (pullup) {
    gpio_set(pin.port, pin.pin);
  }
}

void set_pin_output(const TestPin &pin) {
  gpio_set_mode(pin.port, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, pin.pin);
}

uint16_t read_adc_channel(uint8_t channel) {
  uint8_t channels[] = {channel};
  adc_set_regular_sequence(ADC1, 1, channels);
  adc_start_conversion_direct(ADC1);
  while (!adc_eoc(ADC1)) {
  }
  return adc_read_regular(ADC1);
}

void handle_command(const tester::Command &command) {
  switch (command.type) {
    case tester::CommandType::Ping:
      usb_write_line("OK PONG");
      break;

    case tester::CommandType::PinMode:
      if (command.pinMode == tester::PinModeValue::Input) {
        set_pin_input(kPins[command.pin], false);
      } else if (command.pinMode == tester::PinModeValue::InputPullup) {
        set_pin_input(kPins[command.pin], true);
      } else {
        set_pin_output(kPins[command.pin]);
      }
      send_pin_prefix("PINMODE", command.pin);
      usb_write_line(tester::pinModeName(command.pinMode));
      break;

    case tester::CommandType::DigitalWrite:
      if (command.value) {
        gpio_set(kPins[command.pin].port, kPins[command.pin].pin);
      } else {
        gpio_clear(kPins[command.pin].port, kPins[command.pin].pin);
      }
      send_pin_prefix("DWRITE", command.pin);
      usb_write_uint(static_cast<uint32_t>(command.value));
      usb_write_text("\r\n");
      break;

    case tester::CommandType::DigitalRead:
      send_pin_prefix("DREAD", command.pin);
      usb_write_uint((gpio_get(kPins[command.pin].port, kPins[command.pin].pin) != 0) ? 1 : 0);
      usb_write_text("\r\n");
      break;

    case tester::CommandType::AnalogRead:
      if (!kPins[command.pin].analog) {
        send_error("pin is not analog-capable");
        break;
      }
      gpio_set_mode(kPins[command.pin].port, GPIO_MODE_INPUT, GPIO_CNF_INPUT_ANALOG, kPins[command.pin].pin);
      send_pin_prefix("AREAD", command.pin);
      usb_write_uint(read_adc_channel(kPins[command.pin].adcChannel));
      usb_write_text("\r\n");
      break;

    case tester::CommandType::Rs485SendHex:
      gpio_set(kRs485DePort, kRs485DePin);
      delay_cycles(300);
      for (std::size_t index = 0; index < command.byteCount; ++index) {
        usart_send_blocking(kRs485Usart, command.bytes[index]);
      }
      while ((USART_SR(kRs485Usart) & USART_SR_TC) == 0) {
      }
      delay_cycles(300);
      gpio_clear(kRs485DePort, kRs485DePin);
      usb_write_text("OK RS485 SENT ");
      usb_write_uint(static_cast<uint32_t>(command.byteCount));
      usb_write_text("\r\n");
      break;

    case tester::CommandType::Rs485Read: {
      char hex[sizeof(rxBuffer) * 2 + 1];
      capture_rs485();
      tester::bytesToHex(rxBuffer, rxLength, hex, sizeof(hex));
      rxLength = 0;
      usb_write_text("OK RS485 RXHEX ");
      usb_write_line(hex);
      break;
    }

    case tester::CommandType::Rs485Baud:
      configure_rs485_baud(static_cast<uint32_t>(command.value));
      usb_write_text("OK RS485 BAUD ");
      usb_write_uint(rs485Baud);
      usb_write_text("\r\n");
      break;
  }
}

void process_line(const char *line) {
  const tester::ParseResult result = tester::parseCommand(line);
  if (!result.ok) {
    send_error(result.error);
    return;
  }
  handle_command(result.command);
}

void usb_rx_callback(usbd_device *dev, uint8_t ep) {
  (void)ep;
  char buffer[64];
  const uint16_t length = usbd_ep_read_packet(dev, kEndpointOut, buffer, sizeof(buffer));
  for (uint16_t index = 0; index < length; ++index) {
    const char c = buffer[index];
    if (c == '\n' || c == '\r') {
      if (inputLength > 0) {
        inputLine[inputLength] = '\0';
        process_line(inputLine);
        inputLength = 0;
      }
    } else if (inputLength < sizeof(inputLine) - 1) {
      inputLine[inputLength++] = c;
    } else {
      inputLength = 0;
      send_error("command too long");
    }
  }
}

void usb_set_config(usbd_device *dev, uint16_t value) {
  (void)value;
  usbd_ep_setup(dev, kEndpointNotify, USB_ENDPOINT_ATTR_INTERRUPT, 16, nullptr);
  usbd_ep_setup(dev, kEndpointOut, USB_ENDPOINT_ATTR_BULK, 64, usb_rx_callback);
  usbd_ep_setup(dev, kEndpointIn, USB_ENDPOINT_ATTR_BULK, 64, nullptr);
  usbd_register_control_callback(dev, USB_REQ_TYPE_CLASS | USB_REQ_TYPE_INTERFACE,
                                 USB_REQ_TYPE_TYPE | USB_REQ_TYPE_RECIPIENT, usb_control_request);
}

usbd_request_return_codes usb_control_request(usbd_device *, usb_setup_data *req, uint8_t **buf, uint16_t *len,
                                             usbd_control_complete_callback *) {
  static usb_cdc_line_coding lineCoding = {
      .dwDTERate = 115200,
      .bCharFormat = USB_CDC_1_STOP_BITS,
      .bParityType = USB_CDC_NO_PARITY,
      .bDataBits = 8,
  };

  if (req->bRequest == USB_CDC_REQ_SET_CONTROL_LINE_STATE) {
    return USBD_REQ_HANDLED;
  }
  if (req->bRequest == USB_CDC_REQ_GET_LINE_CODING) {
    *buf = reinterpret_cast<uint8_t *>(&lineCoding);
    *len = sizeof(lineCoding);
    return USBD_REQ_HANDLED;
  }
  if (req->bRequest == USB_CDC_REQ_SET_LINE_CODING) {
    if (*len < sizeof(lineCoding)) {
      return USBD_REQ_NOTSUPP;
    }
    std::memcpy(&lineCoding, *buf, sizeof(lineCoding));
    return USBD_REQ_HANDLED;
  }
  return USBD_REQ_NOTSUPP;
}

void clock_setup() {
  rcc_clock_setup_pll(&rcc_hse_configs[RCC_CLOCK_HSE8_72MHZ]);
  rcc_periph_clock_enable(RCC_GPIOA);
  rcc_periph_clock_enable(RCC_GPIOB);
  rcc_periph_clock_enable(RCC_AFIO);
  rcc_periph_clock_enable(RCC_ADC1);
  rcc_periph_clock_enable(RCC_USART1);
  rcc_periph_clock_enable(RCC_USB);
}

void gpio_setup() {
  gpio_set_mode(GPIOA, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO12);
  gpio_clear(GPIOA, GPIO12);
  delay_cycles(400000);
  gpio_set_mode(GPIOA, GPIO_MODE_INPUT, GPIO_CNF_INPUT_FLOAT, GPIO12);

  gpio_set_mode(GPIOA, GPIO_MODE_OUTPUT_50_MHZ, GPIO_CNF_OUTPUT_ALTFN_PUSHPULL, GPIO9);
  gpio_set_mode(GPIOA, GPIO_MODE_INPUT, GPIO_CNF_INPUT_FLOAT, GPIO10);
  gpio_set_mode(kRs485DePort, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, kRs485DePin);
  gpio_clear(kRs485DePort, kRs485DePin);

  for (const TestPin &pin : kPins) {
    set_pin_input(pin, false);
  }
}

void adc_setup() {
  adc_power_off(ADC1);
  adc_disable_scan_mode(ADC1);
  adc_set_single_conversion_mode(ADC1);
  adc_set_sample_time_on_all_channels(ADC1, ADC_SMPR_SMP_55DOT5CYC);
  adc_power_on(ADC1);
  delay_cycles(80000);
  adc_reset_calibration(ADC1);
  adc_calibrate(ADC1);
}

void rs485_setup() {
  configure_rs485_baud(rs485Baud);
}

void usb_setup() {
  usbDevice = usbd_init(&st_usbfs_v1_usb_driver, &kDeviceDescriptor, &kUsbConfig.config, kUsbStrings,
                        sizeof(kUsbStrings) / sizeof(kUsbStrings[0]), controlBuffer, sizeof(controlBuffer));
  usbd_register_set_config_callback(usbDevice, usb_set_config);
}

}  // namespace

int main() {
  clock_setup();
  gpio_setup();
  adc_setup();
  rs485_setup();
  usb_setup();

  while (true) {
    usbd_poll(usbDevice);
    capture_rs485();
  }
}
