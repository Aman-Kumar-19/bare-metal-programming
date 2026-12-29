# 🔗 Linker Script & Memory Initialization

How your code and variables get their addresses, and how RAM is prepared before `main()`.

Target: **PIC32CX1025SG61128** (Cortex-M4F, 1 MB Flash, 256 KB SRAM)

---

## 🧭 The Build Flow

```
main.c  ──compile──►  main.o  ──┐
startup.c ─compile─►  startup.o ├──link (linker.ld)──►  app.elf  ──►  app.hex
```

The compiler produces sections but no final addresses. The **linker script** assigns them.

---

## 📦 Sections

| Section    | Contains                              | Stored in | Used from |
|------------|---------------------------------------|-----------|-----------|
| `.vectors` | Initial stack pointer, handlers       | Flash     | Flash     |
| `.text`    | Code                                  | Flash     | Flash     |
| `.rodata`  | `const` data, string literals         | Flash     | Flash     |
| `.data`    | Globals/statics with non-zero values  | Flash     | SRAM      |
| `.bss`     | Globals/statics that start as zero    | nowhere   | SRAM      |

```c
const int limit = 100;   /* .rodata */
int speed = 10;          /* .data   */
int count;               /* .bss    */
static int errors = 0;   /* .bss    */
```

---

## 📍 LMA vs VMA

`.data` has two addresses:

* **LMA** (load address): where the initial values are stored, in Flash
* **VMA** (virtual address): where the program reads and writes them, in SRAM

SRAM loses its content at power-off, so startup code copies the values from LMA to VMA.

---

## 📝 Minimal Linker Script (`linker.ld`)

```ld
ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 1024K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 256K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);   /* stack grows downwards */

SECTIONS
{
    .text :
    {
        KEEP(*(.vectors))              /* must be first in Flash */
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    _sidata = LOADADDR(.data);         /* LMA of .data */

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM
}
```

---

## 🚀 Startup Code (`startup.c`)

```c
#include <stdint.h>

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
extern int main(void);

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    while (dst < &_edata)      /* copy .data from Flash to SRAM */
        *dst++ = *src++;

    for (dst = &_sbss; dst < &_ebss; dst++)   /* zero .bss */
        *dst = 0u;

    main();

    while (1) { }              /* main() should never return */
}

void Default_Handler(void)
{
    while (1) { }
}

/* Only the first entries are shown. Add the rest as you use them. */
__attribute__((section(".vectors"), used))
const uintptr_t vector_table[] =
{
    (uintptr_t)&_estack,           /* initial MSP */
    (uintptr_t)Reset_Handler,
    (uintptr_t)Default_Handler,    /* NMI */
    (uintptr_t)Default_Handler     /* HardFault */
};
```

> If you build with the hardware FPU, enable it (`SCB->CPACR`) in `Reset_Handler` before any floating-point code runs.

---

## 🛠️ Build and Inspect

```sh
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -Os -ffreestanding \
  -fno-tree-loop-distribute-patterns -nostdlib \
  -T linker.ld startup.c main.c -Wl,-Map=app.map -o app.elf

arm-none-eabi-size app.elf          # text, data, bss
arm-none-eabi-objdump -h app.elf    # VMA and LMA of each section
arm-none-eabi-nm -n app.elf         # symbols sorted by address
```

`-fno-tree-loop-distribute-patterns` stops GCC from replacing the startup loops with `memcpy`/`memset`, which are not linked here.

**Memory usage:** Flash = `text + data`, static RAM = `data + bss` (stack not included).

---

## 🐞 Common Bugs

| Symptom | Likely cause |
|---------|--------------|
| Initialized global holds garbage | `.data` not copied, or missing `AT > FLASH` |
| "Zero" global is not zero | `.bss` not cleared |
| Nothing runs after reset | Vector table not at `0x00000000`, or removed because `KEEP` is missing |
| `region RAM overflowed` at link time | Static data is too large |
| Random HardFaults under load | Stack has grown into `.bss` |

> A bootloader changes the application's Flash `ORIGIN`, and the application must then set `SCB->VTOR` to its own vector table.
