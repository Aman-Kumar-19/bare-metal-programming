# CAN Loopback Example

Sends one frame in internal loopback mode and checks that it comes back.

## Hardware
- Only the MCU board. No transceiver or wiring is needed.
- GCLK0 at 48 MHz

## Expected Result
`loopback_ok` is `true` in the debugger.
