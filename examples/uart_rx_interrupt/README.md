# UART Receive Interrupt Example

Bytes are received by the SERCOM7 interrupt, stored in a ring buffer and echoed from the main loop.

## Hardware
- TX: PC12, RX: PC13
- USB-to-serial adapter (3.3 V levels) with a common ground
- 115200 baud, 8N1, GCLK0 at 48 MHz

## Expected Result
The terminal shows `Ready`, then echoes what you type.
