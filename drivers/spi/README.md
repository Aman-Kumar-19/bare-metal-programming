# SPI Driver – PIC32CX

A blocking SPI host driver on **SERCOM0**, using direct register access.

## Pins

| Signal | Pin  | SERCOM pad |
|--------|------|------------|
| MOSI   | PA04 | PAD0 |
| SCK    | PA05 | PAD1 |
| CS     | PA06 | GPIO (software controlled) |
| MISO   | PA07 | PAD3 |

## Clock

`f_sck = f_ref / (2 × (BAUD + 1))`, with `f_ref` = 48 MHz (GCLK0).
The range is 93.75 kHz to 24 MHz. Check the datasheet and your wiring before using high speeds.

## Modes

| Mode | CPOL | CPHA |
|------|------|------|
| 0 | 0 | 0 |
| 1 | 0 | 1 |
| 2 | 1 | 0 |
| 3 | 1 | 1 |

Use the mode given in the datasheet of the device you are talking to.

## Limitations

* Polling only, with no timeouts
* One instance, fixed pins
