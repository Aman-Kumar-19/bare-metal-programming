#ifndef WDT_DRV_H
#define WDT_DRV_H

#include <stdint.h>
#include <stdbool.h>

/* Time-out, counted on the 1.024 kHz watchdog clock */
typedef enum
{
    WDT_PERIOD_250MS = 5,   /* 256 cycles   */
    WDT_PERIOD_500MS = 6,   /* 512 cycles   */
    WDT_PERIOD_1S    = 7,   /* 1024 cycles  */
    WDT_PERIOD_2S    = 8,   /* 2048 cycles  */
    WDT_PERIOD_4S    = 9,   /* 4096 cycles  */
    WDT_PERIOD_8S    = 10,  /* 8192 cycles  */
    WDT_PERIOD_16S   = 11   /* 16384 cycles */
} wdt_period_t;

/* Start the watchdog. It resets the MCU unless fed in time. */
void wdt_start(wdt_period_t period);

/* Restart the time-out */
void wdt_feed(void);

/* True if the last reset came from the watchdog */
bool wdt_caused_reset(void);

#endif /* WDT_DRV_H */
