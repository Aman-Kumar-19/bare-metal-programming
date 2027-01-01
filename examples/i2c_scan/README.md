# I2C Scan Example

Tries every address from `0x08` to `0x77` and records which ones answer.

## Hardware
- SDA: PD09, SCL: PD08
- External pull-up resistors (4.7 kΩ is a common starting value)
- A common ground with the device

## Expected Result
Halt in the debugger: `found[address]` is `true` for each device that answered.
