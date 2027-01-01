# 🐕 Watchdog Timer

A timer that resets the MCU if the software stops checking in.

---

## ⚙️ How It Works

```
start ──► counting ──► fed in time ──► count restarts
                  └──► not fed     ──► system reset
```

It runs from a 1.024 kHz low-power clock, so it keeps working if the main clock setup is wrong.

---

## 🍽️ Where to Feed It

| Place | Verdict |
|-------|---------|
| Main loop | Good: proves the loop is running |
| Timer interrupt | Bad: interrupts can run while the main loop is stuck |
| Inside wait loops | Bad: hides the hang |

With several tasks, let each one set a flag, and feed only when all flags are set.

---

## 🔑 Feeding

Write `0xA5` to `CLEAR`. Writing any other value resets the MCU at once.

---

## 🔁 Detecting a Watchdog Reset

```c
if (RSTC_REGS->RSTC_RCAUSE & RSTC_RCAUSE_WDT_Msk)
{
    /* record it, then enter a safe state if it keeps happening */
}
```

RAM is not a reliable place for a reset counter unless startup leaves that area untouched.

---

## 🐞 Common Problems

| Symptom | Check |
|---------|-------|
| Constant resets at startup | A long initialization exceeds the period |
| Never resets | Not enabled, or fed from an interrupt |
| Resets during debugging | Debugger halt behaviour of the watchdog |
