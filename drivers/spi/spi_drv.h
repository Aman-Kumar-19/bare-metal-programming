#ifndef SPI_DRV_H
#define SPI_DRV_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/*
 * SERCOM0 as SPI host
 *   PA04 -> MOSI (PAD0)
 *   PA05 -> SCK  (PAD1)
 *   PA06 -> CS   (GPIO, active low)
 *   PA07 -> MISO (PAD3)
 */

/* SPI mode: (CPOL, CPHA) */
typedef enum
{
    SPI_MODE_0 = 0,   /* 0, 0 */
    SPI_MODE_1,       /* 0, 1 */
    SPI_MODE_2,       /* 1, 0 */
    SPI_MODE_3        /* 1, 1 */
} spi_mode_t;

/*
 * Initialise the peripheral.
 * Returns false if the clock cannot be reached from a 48 MHz reference.
 * The actual clock is rounded down to the nearest possible value.
 */
bool spi_init(uint32_t clock_hz, spi_mode_t mode);

/* Chip select control */
void spi_select(void);
void spi_deselect(void);

/* Send one byte and return the byte received at the same time */
uint8_t spi_transfer(uint8_t data);

/* Full-duplex block transfer. tx or rx may be NULL. */
void spi_transfer_buffer(const uint8_t *tx, uint8_t *rx, size_t len);

#endif /* SPI_DRV_H */
