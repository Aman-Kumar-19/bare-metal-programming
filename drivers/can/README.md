# CAN Driver – PIC32CX

Polling driver for **CAN0**: classic CAN, 11-bit IDs, 500 kbit/s.

## Pins
- TX: PA22
- RX: PA23

A real bus needs a CAN transceiver and 120 Ω termination at both ends. Internal loopback needs neither.

## Bit Timing
48 MHz / 6 = 8 MHz, 16 time quanta per bit, sample point 87.5 %.
For a real bus, use a crystal-based clock: the internal oscillator may not be accurate enough.

## Limitations
- No CAN FD, extended IDs or interrupts
- One acceptance filter
- No automatic bus-off recovery
- Message RAM must be in the first 64 KB of SRAM (`can_init()` checks this)
- Not tested on hardware
