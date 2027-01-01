# Watchdog Driver – PIC32CX

Start and feed the WDT, and check whether it caused the last reset.

## Usage
1. Check `wdt_caused_reset()` early in `main()`
2. `wdt_start(WDT_PERIOD_2S)`
3. Call `wdt_feed()` from the main loop, within the period

## Limitations
- Normal mode only (no window mode or early warning)
- Assumes the watchdog is not forced on by the NVM user row

See [`notes/WATCHDOG.md`](../../notes/WATCHDOG.md).
