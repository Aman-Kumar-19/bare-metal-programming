/**
 * @file main.c
 * @brief Toggle an LED on each RTC compare match
 */

#include "gpio_drv.h"
#include "rtc_timer.h"

#define LED_PORT   GPIO_PORT2   /* PORTC */
#define LED_PIN    21

int main(void)
{
    gpio_configure_pin(LED_PORT, LED_PIN, GPIO_DIR_OUTPUT);

    /* Period depends on the RTC clock source */
    RTC_Timer_Init(1);
    RTC_Timer_Start();

    while (1)
    {
        if (RTC_Timer_Expired())
            gpio_write_toggle(LED_PORT, LED_PIN);
    }
}
