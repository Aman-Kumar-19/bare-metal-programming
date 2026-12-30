# SPI Loopback Example

Sends four bytes and checks that the same bytes come back.

## Hardware
- MCU: PIC32CX1025SG61128
- Wire: PA04 (MOSI) to PA07 (MISO)
- Clock: 1 MHz, SPI mode 0

## Result
`loopback_ok` is `true` when the received data matches.
