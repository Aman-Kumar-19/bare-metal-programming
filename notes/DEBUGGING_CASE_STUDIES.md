# 🕵️ Debugging Case Studies

Bugs found in this repository's own code, and what each one teaches.

---

## 1. Clock enabled in the wrong register

```c
MCLK_REGS->MCLK_APBAMASK |= MCLK_APBDMASK_SERCOM6_Msk;   /* bug */
MCLK_REGS->MCLK_APBDMASK |= MCLK_APBDMASK_SERCOM6_Msk;   /* fix */
```

It compiles, because a mask is only a number. SERCOM6 gets no bus clock from this line.
**Lesson:** the register and the mask prefix must match.

## 2. `=` instead of `&` in a wait loop

```c
while (!(GCLK_REGS->GCLK_PCHCTRL[id] = GCLK_PCHCTRL_CHEN_Msk));  /* bug */
while (!(GCLK_REGS->GCLK_PCHCTRL[id] & GCLK_PCHCTRL_CHEN_Msk));  /* fix */
```

The buggy loop writes the register, clearing the other fields, and exits at once.
It can go unnoticed because a generator field of 0 selects GCLK0.
**Lesson:** a loop that never waits is as suspicious as one that never ends.

## 3. Wrong header name

`i2c_drv.c` included `"i2c.h"`, but the file is `i2c_drv.h`.

## 4. Enum names that do not exist

The GPIO example used `GPIO_PORT_C`, while the enum defines `GPIO_PORT2`.

**Lesson for 3 and 4:** build every file and example, ideally automatically on each push.

## 5. Wrong interrupt bits

The timer callback code used `1 << channel`. For TC, bits 0 and 1 are `OVF` and `ERR`, while `MC0` and `MC1` are bits 4 and 5.
**Lesson:** use the named masks.

## 6. Enum values that do not match the register

`TC_MODE_16BIT` was 1, but 1 in `CTRLA.MODE` selects 8-bit mode.
**Lesson:** check enum values that are written straight into a register.

## 7. Success reported on NACK

`i2c_start()` waited for `MB` on writes. `MB` is also set when the address is not acknowledged, so the flag alone does not mean success.
**Lesson:** after the wait, check `RXNACK`.
