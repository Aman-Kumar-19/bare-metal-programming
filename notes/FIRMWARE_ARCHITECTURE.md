# 🏗️ Clean Firmware Architecture

## 🧱 Layers

```
Application      what the product does
    ↓
Drivers          how one peripheral works
    ↓
Hardware         registers
```

Calls go downwards. Drivers report upwards through return values or callbacks, and never include application headers.

---

## 📂 One Module, Two Files

* `xxx_drv.h`: the public types and functions
* `xxx_drv.c`: registers, private helpers (`static`)

The application should not need to know a register name.

---

## 🔌 Callbacks Instead of Upward Calls

```c
#include <stddef.h>
#include <stdint.h>

typedef void (*rx_callback_t)(uint8_t byte);

static rx_callback_t rx_callback;

void uart_on_receive(rx_callback_t cb)
{
    rx_callback = cb;
}

void uart_rx_isr_body(uint8_t byte)
{
    if (rx_callback != NULL)
        rx_callback(byte);
}
```

---

## ✅ Guidelines

* Return a status from anything that can fail
* Give every hardware wait a timeout
* Keep ISRs short: record the event, handle it in the main loop
* Put board pin choices in one place
* Avoid hidden global state between modules

## 🔭 Where This Repo Can Improve

* Several waits have no timeout
* Pins and instances are fixed inside some drivers
