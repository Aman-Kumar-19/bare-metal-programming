#ifndef SERCOM7_USART_H
#define SERCOM7_USART_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize SERCOM7 USART peripheral
 *
 * @param baudrate Desired baud rate (e.g., 9600, 115200)
 */
void SERCOM7_USART_Init(uint32_t baudrate);

/**
 * @brief Send one byte over USART
 */
void SERCOM7_USART_WriteByte(uint8_t data);

/**
 * @brief Receive one byte over USART
 */
uint8_t SERCOM7_USART_ReadByte(void);

/**
 * @brief Send a null-terminated string over USART
 */
void SERCOM7_USART_WriteString(const char *str);

/**
 * @brief Receive in the background using the RXC interrupt
 *
 * Call after SERCOM7_USART_Init(). Do not use SERCOM7_USART_ReadByte()
 * once this is enabled.
 */
void SERCOM7_USART_EnableRxInterrupt(void);

/**
 * @brief Take one byte from the receive buffer without blocking
 *
 * @return false if the buffer is empty
 */
bool SERCOM7_USART_TryReadByte(uint8_t *data);

#endif /* SERCOM7_USART_H */
