# 🔧 Register-Level Programming

Peripherals are controlled by reading and writing memory addresses. This note covers how to do that safely.

---

## 📖 Reading a Datasheet

For any peripheral, find these in order:

1. **Block diagram**: what connects to what
2. **Clocks**: bus clock (`MCLK`) and functional clock (`GCLK`)
3. **Pins**: which pins and which mux function
4. **Initialization** rules: enable-protected and synchronized registers
5. **Register descriptions**: bit fields and reset values

---

## 🧮 Bit Manipulation

```c
#include <stdint.h>

#define BIT(n)   (1UL << (n))

uint32_t set_bit(uint32_t r, uint32_t n)    { return r |  BIT(n); }
uint32_t clear_bit(uint32_t r, uint32_t n)  { return r & ~BIT(n); }
uint32_t toggle_bit(uint32_t r, uint32_t n) { return r ^  BIT(n); }

/* Replace a multi-bit field */
uint32_t write_field(uint32_t r, uint32_t mask, uint32_t pos, uint32_t value)
{
    return (r & ~mask) | ((value << pos) & mask);
}
```

---

## ⚠️ Safe Write Patterns

### 1. Use SET / CLR registers

```c
PORT_REGS->GROUP[0].PORT_OUT |= (1UL << 16);    /* read-modify-write */
PORT_REGS->GROUP[0].PORT_OUTSET = (1UL << 16);  /* single write      */
```

An interrupt can run between the read and the write of the first line, and its change is then lost.

### 2. Write-1-to-clear flags: use `=`

```c
TC0_REGS->COUNT16.TC_INTFLAG = TC_INTFLAG_MC0_Msk;   /* clears only MC0 */
```

With `|=`, every flag that is currently set is read as 1, written back and cleared.

### 3. Wait for synchronization

```c
ADC0_REGS->ADC_CTRLA |= ADC_CTRLA_ENABLE_Msk;
while (ADC0_REGS->ADC_SYNCBUSY) { }
```

---

## 🧷 `volatile`

It tells the compiler that every access matters. Vendor headers already mark registers with it. You need it for your own variables shared with an ISR or DMA.

`volatile` does **not** make an operation atomic.
