# STM32F103 RS-485 Tester

USB-controlled STM32F103 tester firmware for exercising RS-485 messages and checking GPIO/ADC levels from other MCUs.

## Current Target

- Board: STM32F103C6 Blue Pill by default, with an STM32F103C8 build target also available
- Computer command interface: native USB CDC ACM on `PA11` / `PA12`
- RS-485 bus: USART1 on `PA9` TX, `PA10` RX, `PA8` driver-enable, default `115200` baud
- Test inputs/outputs: logical pins documented in [docs/hardware.md](docs/hardware.md)

## Build and Test

Clone with submodules, or initialize them after cloning:

```sh
git submodule update --init --recursive
```

```sh
make native-usb-f103c6
pio test -e native
pio run -e bluepill_f103c6
```

Flash the native USB C6 firmware with ST-LINK:

```sh
make flash-native-usb-f103c6
```

The older Arduino UART build remains available for comparison:

```sh
pio run -e bluepill_f103c6 -t upload
```

Open the command port:

```sh
pio device monitor -b 115200
```

Change the RS-485 UART baud rate at runtime over USB CDC:

```text
RS485 BAUD 9600
```
