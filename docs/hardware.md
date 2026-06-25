# Hardware Notes

## STM32F103 Blue Pill Connections

| Function | STM32F103 pin | Notes |
| --- | --- | --- |
| USB D- | PA11 | Native USB CDC command interface |
| USB D+ | PA12 | Native USB CDC command interface |
| RS-485 TX | PA9 | USART1 TX to DI on RS-485 module |
| RS-485 RX | PA10 | USART1 RX from RO on RS-485 module |
| RS-485 DE/RE | PA8 | High while transmitting, low while receiving |
| A0 / D0 | PA0 | ADC-capable test point |
| A1 / D1 | PA1 | ADC-capable test point |
| A2 / D2 | PA4 | ADC-capable test point |
| A3 / D3 | PA5 | ADC-capable test point |
| A4 / D4 | PA6 | ADC-capable test point |
| A5 / D5 | PA7 | ADC-capable test point |
| A6 / D6 | PB0 | ADC-capable test point |
| A7 / D7 | PB1 | ADC-capable test point |
| D8 | PB10 | Digital-only test point |
| D9 | PB11 | Digital-only test point |

## Electrical Limits

The STM32F103 ADC and GPIO pins are 3.3 V pins. Do not connect 5 V outputs directly unless a divider, level shifter, or other protection circuit is installed. For repeatable automated testing, place series resistance on externally driven digital/ADC test points and share ground between the tester, the RS-485 adapter, and the MCU under test.
