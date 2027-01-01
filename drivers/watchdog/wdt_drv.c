#include "wdt_drv.h"
#include <pic32cx1025sg61128.h>

void wdt_start(wdt_period_t period)
{
    MCLK_REGS->MCLK_APBAMASK |= MCLK_APBAMASK_WDT_Msk;

    /* CONFIG can only be written while the watchdog is disabled */
    WDT_REGS->WDT_CTRLA &= (uint8_t)~WDT_CTRLA_ENABLE_Msk;
    while (WDT_REGS->WDT_SYNCBUSY & WDT_SYNCBUSY_ENABLE_Msk) { }

    WDT_REGS->WDT_CONFIG = WDT_CONFIG_PER((uint8_t)period);

    WDT_REGS->WDT_CTRLA |= WDT_CTRLA_ENABLE_Msk;
    while (WDT_REGS->WDT_SYNCBUSY & WDT_SYNCBUSY_ENABLE_Msk) { }
}

void wdt_feed(void)
{
    /* A previous feed is still being synchronized: nothing to do */
    if (WDT_REGS->WDT_SYNCBUSY & WDT_SYNCBUSY_CLEAR_Msk)
        return;

    WDT_REGS->WDT_CLEAR = WDT_CLEAR_CLEAR_KEY;   /* any other value resets */
}

bool wdt_caused_reset(void)
{
    return (RSTC_REGS->RSTC_RCAUSE & RSTC_RCAUSE_WDT_Msk) != 0u;
}
