# 🐞 Debugging Before `main()`

The board is powered, you set a breakpoint at `main()`, and it is never hit. This note is how to find out why.

Target: **PIC32CX1025SG61128** (Cortex-M4F)

---

## 🧭 Where Can It Stop?

```
Reset → Vector table → Reset_Handler → .data / .bss → system init → main()
  ①          ②               ③               ④              ⑤
```

| Stage | Typical failure |
|-------|-----------------|
| ① Reset | No power, reset line held low, repeated resets |
| ② Vector table | Wrong address, bad initial stack pointer |
| ③ `Reset_Handler` | Not the handler you think is linked |
| ④ Memory init | Wrong linker symbols, fault during copy |
| ⑤ System init | Endless wait on a clock or sync flag |

---

## 🔍 First Five Minutes

Connect the debugger, halt the CPU and read the program counter. With GDB:

```gdb
monitor reset halt        # OpenOCD syntax, other servers differ
x/2wx 0x00000000          # initial SP and Reset_Handler address
info registers pc sp lr
break Reset_Handler
continue
```

Check the first two words (with no bootloader):

* **Word 0 (SP):** inside SRAM, normally the top, `0x20040000`
* **Word 1 (Reset_Handler):** inside Flash, with **bit 0 set** (Thumb state)

Then step with `si` or `next` until behaviour changes.

---

## 💥 Catching a HardFault

A default handler that only loops tells you nothing. This one saves what the CPU pushed on the stack.

```c
#include <pic32cx1025sg61128.h>
#include <stdint.h>

typedef struct
{
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
    uint32_t cfsr, hfsr, mmfar, bfar;
} fault_info_t;

volatile fault_info_t fault_info;

__attribute__((used)) void fault_capture(const uint32_t *frame)
{
    fault_info.r0    = frame[0];
    fault_info.r1    = frame[1];
    fault_info.r2    = frame[2];
    fault_info.r3    = frame[3];
    fault_info.r12   = frame[4];
    fault_info.lr    = frame[5];
    fault_info.pc    = frame[6];    /* where it faulted */
    fault_info.xpsr  = frame[7];
    fault_info.cfsr  = SCB->CFSR;
    fault_info.hfsr  = SCB->HFSR;
    fault_info.mmfar = SCB->MMFAR;
    fault_info.bfar  = SCB->BFAR;

    __BKPT(0);                      /* halts when a debugger is attached */
    while (1) { }
}

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst   lr, #4        \n"    /* which stack was in use? */
        "ite   eq            \n"
        "mrseq r0, msp       \n"
        "mrsne r0, psp       \n"
        "b     fault_capture \n");
}
```

Add `HardFault_Handler` to the vector table, then look up the saved `pc`:

```sh
arm-none-eabi-addr2line -e app.elf -f 0x<pc>   # build with -g
```

### Reading `CFSR`

| Bit | Name | Meaning |
|-----|------|---------|
| 1 | `DACCVIOL` | MPU blocked a data access |
| 9 | `PRECISERR` | Bus error, `BFAR` holds the address if bit 15 is set |
| 10 | `IMPRECISERR` | Delayed bus error, `pc` may be a few instructions late |
| 16 | `UNDEFINSTR` | Undefined instruction |
| 17 | `INVSTATE` | Jumped to an address with bit 0 clear |
| 19 | `NOCP` | FPU used before it was enabled |
| 24 | `UNALIGNED` | Unaligned access |

If the initial stack pointer itself is bad, the handler cannot run either. Check word 0 first.

---

## 🧮 FPU Not Enabled

With `-mfloat-abi=hard`, the first floating-point instruction faults (`NOCP`) unless the FPU is on:

```c
SCB->CPACR |= (0xFu << 20);   /* full access to CP10 and CP11 */
__DSB();
__ISB();
```

Do this at the start of `Reset_Handler`.

---

## ⏳ Stuck in a Loop

No fault, but never reaches `main()`? Halt and see where `pc` is. A common place is a wait like this:

```c
while (!(GCLK_REGS->GCLK_PCHCTRL[id] & GCLK_PCHCTRL_CHEN_Msk)) { }
```

Check that the clock source is running and that the register and mask are the intended ones. A timeout makes the failure visible:

```c
uint32_t timeout = 100000u;
while (!ready() && --timeout) { }
if (timeout == 0u) { error_handler(); }
```

---

## 🔁 Resetting Again and Again

Read the reset cause early and keep it for inspection:

```c
volatile uint8_t reset_cause;
reset_cause = RSTC_REGS->RSTC_RCAUSE;
```

| Flag | Cause |
|------|-------|
| `POR` | Power-on |
| `BODCORE` / `BODVDD` | Supply dipped (brown-out) |
| `EXT` | Reset pin |
| `WDT` | Watchdog not serviced in time |
| `SYST` | Software requested reset |

---

## ✅ Checklist

1. Are power and the reset line good?
2. Are words 0 and 1 of the vector table sensible?
3. Is `Reset_Handler` reached?
4. Do the linker symbols match the startup code?
5. Is it faulting, looping or resetting?
