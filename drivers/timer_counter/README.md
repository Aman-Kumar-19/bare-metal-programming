# ⏱️ Timer / Counter Driver – PIC32CX

A register-level driver for TC0 to TC7 in **16-bit mode**.

## Features
* Normal and match frequency generation, normal and match PWM
* Prescaler selection (1 to 1024), applied at `tc_init()`
* Compare match polling and compare callbacks on MC0 and MC1
* Input capture setup and blocking capture read
* One-shot and count direction control

## Usage
```c
tc_init(0, TC_MODE_16BIT, TC_PRESCALER_DIV1024, TC_WAVE_MFRQ, 23437);
tc_start(0);

while (!tc_compare_match(0)) { }
```

## Callbacks
`tc_register_callback(tc, channel, fn)` enables the compare interrupt and the NVIC line. The vector table must point to `TCx_Handler`.

## Limitations
* No 8-bit or 32-bit mode
* PWM output needs the pin mux to be set by the application
* Capture from pins or events needs extra pin or Event System setup
* `tc_capture_read()` blocks without a timeout
* Not tested on all modes

## Files
* `timer_counter_drv.h`: public API
* `timer-counter_drv.c`: implementation

See [`examples/tc_blink`](../../examples/tc_blink).
