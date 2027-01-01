# Watchdog Reset Example

Blinks while feeding the watchdog, then stops feeding to simulate a hang.

## Hardware
- LED on PC21 (blinks)
- LED on PA16 (shows a watchdog reset)

## Expected Result
PC21 toggles 10 times, the MCU resets about 2 s later, and PA16 is then driven high. Whether high means lit depends on the board.
