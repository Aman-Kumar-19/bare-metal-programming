# PWM LED Fade Example

Fades an LED up and down using TC2 in normal PWM mode.

## Hardware
- LED on PA16 (TC2 WO0)
- GCLK0 at 48 MHz

## How It Works
The 16-bit counter wraps every 65536 clocks, about 732 Hz. `CC0` sets the duty cycle.

## Expected Result
The LED brightness rises and falls. With an active-low LED the direction is reversed.
