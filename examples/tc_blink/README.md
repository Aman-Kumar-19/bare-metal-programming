# TC0 Blink Example

Toggles an LED using TC0 in match frequency mode.

## Hardware
- LED on PC21
- GCLK0 at 48 MHz

## How It Works
48 MHz / 1024 = 46875 Hz. With a compare value of 23437, a match occurs about every 0.5 s.

## Expected Result
The LED changes state about every 0.5 s, if TC0 receives its clock.
