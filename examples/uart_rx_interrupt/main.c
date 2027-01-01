/**
 * @file main.c
 * @brief Echo characters received by interrupt on SERCOM7
 */

#include "sercom7_usart.h"

int main(void)
{
    uint8_t byte;

    SERCOM7_USART_Init(115200u);
    SERCOM7_USART_EnableRxInterrupt();
    SERCOM7_USART_WriteString("Ready\r\n");

    while (1)
    {
        /* Other work can run here; reception continues in the ISR */
        if (SERCOM7_USART_TryReadByte(&byte))
            SERCOM7_USART_WriteByte(byte);
    }
}
