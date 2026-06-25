# USB Command Protocol

Commands are ASCII lines terminated by `\n` or `\r\n`. Responses are ASCII lines. The current STM32F103C6 firmware uses native USB CDC ACM on `PA11`/`PA12` for the computer command link.

## Commands

| Command | Response | Description |
| --- | --- | --- |
| `PING` | `OK PONG` | Checks that firmware is responsive |
| `PINMODE <pin> INPUT` | `OK PINMODE <pin> INPUT` | Sets a pin as high impedance input |
| `PINMODE <pin> INPUT_PULLUP` | `OK PINMODE <pin> INPUT_PULLUP` | Enables internal pull-up |
| `PINMODE <pin> OUTPUT` | `OK PINMODE <pin> OUTPUT` | Sets a pin as output |
| `DWRITE <pin> <0|1>` | `OK DWRITE <pin> <0|1>` | Writes a digital output |
| `DREAD <pin>` | `OK DREAD <pin> <0|1>` | Reads a digital level |
| `AREAD <pin>` | `OK AREAD <pin> <raw>` | Reads a 12-bit ADC-capable pin |
| `RS485 SENDHEX <hex>` | `OK RS485 SENT <bytes>` | Sends hex bytes on the RS-485 bus |
| `RS485 READ` | `OK RS485 RXHEX <hex>` | Returns and clears received RS-485 bytes |
| `RS485 BAUD <baud>` | `OK RS485 BAUD <baud>` | Sets the RS-485 UART baud rate without reflashing |

`<pin>` may be `D0` through `D9` for digital operations. `AREAD` accepts `A0` through `A7`, or the matching `D0` through `D7` aliases.

Supported RS-485 baud rates are `1200`, `2400`, `4800`, `9600`, `19200`, `38400`, `57600`, `115200`, and `230400`. The default after reset is `115200`.

Errors return `ERR <reason>`.
