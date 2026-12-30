# ⚖️ RTOS vs Bare-Metal

| | Bare-metal | RTOS |
|---|-----------|------|
| Structure | Main loop plus interrupts | Tasks plus scheduler |
| Memory use | Lowest | Kernel and one stack per task |
| Timing | Depends on the longest loop path | Priority-based preemption |
| Shared data | Protect against ISRs | Protect against ISRs and tasks |
| Good for | Small, fixed jobs | Several jobs with different deadlines |

---

## 🔁 A Cooperative Loop with SysTick

Often enough before an RTOS is needed.

```c
#include <pic32cx1025sg61128.h>
#include <stdint.h>

static volatile uint32_t tick_ms;

void SysTick_Handler(void)
{
    tick_ms++;
}

void fast_task(void);
void slow_task(void);

void scheduler_run(void)
{
    uint32_t fast_last = 0, slow_last = 0;

    SysTick_Config(48000000u / 1000u);   /* 1 ms at 48 MHz */

    while (1)
    {
        uint32_t now = tick_ms;

        /* Unsigned subtraction stays correct when the tick wraps */
        if (now - fast_last >= 10u)  { fast_last = now; fast_task(); }
        if (now - slow_last >= 500u) { slow_last = now; slow_task(); }
    }
}
```

Each task must return quickly, or it delays all the others.

---

## 🤔 Move to an RTOS When

* A long job must not delay an urgent one
* State machines for waiting become hard to follow
* You need a stack that expects one (some network or USB stacks)

An RTOS adds its own problems: stack overflow, deadlock and priority inversion.
