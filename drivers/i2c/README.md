# I2C Driver – PIC32CX

Blocking I2C host driver on **SERCOM6**, about 100 kHz from a 48 MHz GCLK0.

## Pins
- SDA: PD09 (PAD0)
- SCL: PD08 (PAD1)

Use external pull-up resistors. The internal ones are too weak for reliable use.

## Usage
1. `i2c_init()`
2. `i2c_start(address, read)` returns `false` on NACK
3. `i2c_write()` or `i2c_read(ack)`
4. `i2c_stop()` after writes or a failed start

`i2c_read(false)` already sends STOP after the last byte.

## Limitations
- Transfer waits time out; setup and synchronization waits do not
- `i2c_read()` returns `0xFF` on timeout, which cannot be told apart from data
- Bus and arbitration errors are not handled
