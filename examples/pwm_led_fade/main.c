/**
 * @file main.c
 * @brief Fade an LED with PWM from TC2 (output WO0 on PA16)
 */

#include <pic32cx1025sg61128.h>
#include "timer_counter_drv.h"

#define PWM_TC    2
#define PWM_PIN   16   /* PA16 = TC2 WO0, function E */

static void pwm_pin_init(void)
{
    PORT_REGS->GROUP[0].PORT_PMUX[PWM_PIN >> 1] =
        (PORT_REGS->GROUP[0].PORT_PMUX[PWM_PIN >> 1] & 0xF0u) | MUX_PA16E_TC2_WO0;
    PORT_REGS->GROUP[0].PORT_PINCFG[PWM_PIN] |= PORT_PINCFG_PMUXEN_Msk;
}

static void delay(void)
{
    for (volatile uint32_t i = 0; i < 20000u; i++) { }
}

int main(void)
{
    pwm_pin_init();

    /* Normal PWM: period is 65536 counts (about 732 Hz), CC0 sets the duty */
    tc_init(PWM_TC, TC_MODE_16BIT, TC_PRESCALER_DIV1, TC_WAVE_NPWM, 0);
    tc_start(PWM_TC);

    while (1)
    {
        for (uint32_t duty = 0; duty < 0xFF00u; duty += 0x100u)
        {
            tc_set_compare(PWM_TC, duty);
            delay();
        }

        for (uint32_t duty = 0xFF00u; duty > 0u; duty -= 0x100u)
        {
            tc_set_compare(PWM_TC, duty);
            delay();
        }
    }
}
