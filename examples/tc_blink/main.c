/**
 * @file main.c
 * @brief Toggle an LED with TC0, about every 0.5 s
 */

#include "gpio_drv.h"
#include "timer_counter_drv.h"

#define LED_PORT   GPIO_PORT2   /* PORTC */
#define LED_PIN    21

int main(void)
{
    gpio_configure_pin(LED_PORT, LED_PIN, GPIO_DIR_OUTPUT);

    /* 48 MHz / 1024 = 46875 Hz, so 23437 counts is about 0.5 s */
    tc_init(0, TC_MODE_16BIT, TC_PRESCALER_DIV1024, TC_WAVE_MFRQ, 23437);
    tc_start(0);

    while (1)
    {
        if (tc_compare_match(0))
            gpio_write_toggle(LED_PORT, LED_PIN);
    }
}
