# Why Clocks Are Fundamental
Clocks drive:
- CPU execution speed
- Peripheral timing
- Baud rates
- Timers

❌ No clock = nothing works

---

## Typical Clock Tree
- Internal oscillator
- External crystal
- PLL
- Generic clock generators
- Peripheral clock channels
  
Each peripheral:
- Needs a clock source
- Must be explicitly enabled

---

## Clock Enable Rule (COMMON BUG)
Peripheral registers may be:
- Writable
- But non-functional if clock is disabled

📌 Always:
1. Configure clock source
2. Enable peripheral clock
3. Configure peripheral
4. Enable peripheral

---

## Clock Impact on Debugging
Wrong clock causes:
- UART baud mismatch
- Timer drift
- Missed interrupts
- “Code looks right but doesn’t work”


---

## PLL Configuration: 120 MHz from DPLL0

```
DFLL 48 MHz → GCLK1 (÷48) → 1 MHz → DPLL0 (×120) → 120 MHz → GCLK0
```

```c
#include <pic32cx1025sg61128.h>

void clock_120mhz_init(void)
{
    /* 1 MHz reference on GCLK1 */
    GCLK_REGS->GCLK_GENCTRL[1] =
        GCLK_GENCTRL_SRC_DFLL | GCLK_GENCTRL_DIV(48) | GCLK_GENCTRL_GENEN_Msk;
    while (GCLK_REGS->GCLK_SYNCBUSY & GCLK_SYNCBUSY_GENCTRL_GCLK1) { }

    GCLK_REGS->GCLK_PCHCTRL[OSCCTRL_GCLK_ID_FDPLL0] =
        GCLK_PCHCTRL_GEN_GCLK1 | GCLK_PCHCTRL_CHEN_Msk;
    while (!(GCLK_REGS->GCLK_PCHCTRL[OSCCTRL_GCLK_ID_FDPLL0] & GCLK_PCHCTRL_CHEN_Msk)) { }

    /* f = 1 MHz * (LDR + 1) */
    OSCCTRL_REGS->DPLL[0].OSCCTRL_DPLLRATIO = OSCCTRL_DPLLRATIO_LDR(119);
    while (OSCCTRL_REGS->DPLL[0].OSCCTRL_DPLLSYNCBUSY & OSCCTRL_DPLLSYNCBUSY_DPLLRATIO_Msk) { }

    OSCCTRL_REGS->DPLL[0].OSCCTRL_DPLLCTRLB =
        OSCCTRL_DPLLCTRLB_REFCLK_GCLK | OSCCTRL_DPLLCTRLB_LBYPASS_Msk;

    OSCCTRL_REGS->DPLL[0].OSCCTRL_DPLLCTRLA = OSCCTRL_DPLLCTRLA_ENABLE_Msk;
    while (!(OSCCTRL_REGS->DPLL[0].OSCCTRL_DPLLSTATUS & OSCCTRL_DPLLSTATUS_CLKRDY_Msk)) { }

    /* Switch the main clock */
    GCLK_REGS->GCLK_GENCTRL[0] =
        GCLK_GENCTRL_SRC_DPLL0 | GCLK_GENCTRL_DIV(1) | GCLK_GENCTRL_GENEN_Msk;
    while (GCLK_REGS->GCLK_SYNCBUSY & GCLK_SYNCBUSY_GENCTRL_GCLK0) { }
}
```

Before using it:

* Check the silicon errata for DPLL lock behaviour (it is why `LBYPASS` is set here)
* Keep automatic Flash wait states on (the reset default), or set enough wait states
* The drivers in this repo assume a 48 MHz GCLK0. Change their baud and timer values, or clock them from a separate 48 MHz generator
