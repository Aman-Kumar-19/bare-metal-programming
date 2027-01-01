/**
 * @file main.c
 * @brief Let the watchdog reset the MCU, then detect it
 */

#include "gpio_drv.h"
#include "wdt_drv.h"

#define PORT_A     GPIO_PORT0
#define PORT_C     GPIO_PORT2
#define LED_BLINK  21   /* PC21 */
#define LED_WDT    16   /* PA16 */

static void delay(void)
{
    for (volatile uint32_t i = 0; i < 1000000u; i++) { }
}

int main(void)
{
    gpio_configure_pin(PORT_C, LED_BLINK, GPIO_DIR_OUTPUT);
    gpio_configure_pin(PORT_A, LED_WDT, GPIO_DIR_OUTPUT);

    /* This LED changes level after a watchdog reset */
    if (wdt_caused_reset())
        gpio_write_high(PORT_A, LED_WDT);
    else
        gpio_write_low(PORT_A, LED_WDT);

    wdt_start(WDT_PERIOD_2S);

    for (uint32_t i = 0; i < 10u; i++)
    {
        delay();
        gpio_write_toggle(PORT_C, LED_BLINK);
        wdt_feed();
    }

    while (1) { }   /* simulated hang: no more feeding */
}
