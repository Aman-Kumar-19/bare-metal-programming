#include <pic32cx1025sg61128.h>
#include <stdint.h>

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
extern int main(void);

void Default_Handler(void)
{
    while (1) { }
}

#define WEAK_DEFAULT __attribute__((weak, alias("Default_Handler")))

void NonMaskableInt_Handler(void) WEAK_DEFAULT;
void HardFault_Handler(void)      WEAK_DEFAULT;
void SVCall_Handler(void)         WEAK_DEFAULT;
void PendSV_Handler(void)         WEAK_DEFAULT;
void SysTick_Handler(void)        WEAK_DEFAULT;
void TC0_Handler(void)            WEAK_DEFAULT;
void TC1_Handler(void)            WEAK_DEFAULT;
void TC2_Handler(void)            WEAK_DEFAULT;
void TC3_Handler(void)            WEAK_DEFAULT;
void TC4_Handler(void)            WEAK_DEFAULT;
void TC5_Handler(void)            WEAK_DEFAULT;
void TC6_Handler(void)            WEAK_DEFAULT;
void TC7_Handler(void)            WEAK_DEFAULT;
void SERCOM7_2_Handler(void)      WEAK_DEFAULT;

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst;

    for (dst = &_sdata; dst < &_edata; )
        *dst++ = *src++;

    for (dst = &_sbss; dst < &_ebss; )
        *dst++ = 0u;

    main();

    while (1) { }
}

/* Only the handlers this repo uses are listed */
__attribute__((section(".vectors"), used))
const DeviceVectors vector_table =
{
    .pvStack                   = &_estack,
    .pfnReset_Handler          = (void *)Reset_Handler,
    .pfnNonMaskableInt_Handler = (void *)NonMaskableInt_Handler,
    .pfnHardFault_Handler      = (void *)HardFault_Handler,
    .pfnSVCall_Handler         = (void *)SVCall_Handler,
    .pfnPendSV_Handler         = (void *)PendSV_Handler,
    .pfnSysTick_Handler        = (void *)SysTick_Handler,
    .pfnSERCOM7_2_Handler      = (void *)SERCOM7_2_Handler,
    .pfnTC0_Handler            = (void *)TC0_Handler,
    .pfnTC1_Handler            = (void *)TC1_Handler,
    .pfnTC2_Handler            = (void *)TC2_Handler,
    .pfnTC3_Handler            = (void *)TC3_Handler,
    .pfnTC4_Handler            = (void *)TC4_Handler,
    .pfnTC5_Handler            = (void *)TC5_Handler,
    .pfnTC6_Handler            = (void *)TC6_Handler,
    .pfnTC7_Handler            = (void *)TC7_Handler
};
