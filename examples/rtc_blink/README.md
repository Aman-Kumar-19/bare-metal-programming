# RTC Blink Example

Toggles an LED on each RTC compare match.

## Hardware
- LED on PC21

## How It Works
The RTC counts with a prescaler of 1024 and restarts on each match.

## Expected Result
The LED blinks. The rate depends on the RTC clock selected in `OSC32KCTRL`.
