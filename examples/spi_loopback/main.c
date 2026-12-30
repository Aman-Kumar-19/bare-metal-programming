/**
 * @file main.c
 * @brief SPI loopback test
 *
 * Connect PA04 (MOSI) to PA07 (MISO). The received bytes
 * should then match the transmitted bytes.
 */

#include <string.h>
#include "spi_drv.h"

volatile bool loopback_ok;   /* inspect in the debugger */

int main(void)
{
    static const uint8_t tx[] = { 0x00, 0x55, 0xAA, 0xFF };
    uint8_t rx[sizeof(tx)] = { 0 };

    if (spi_init(1000000u, SPI_MODE_0))
    {
        spi_select();
        spi_transfer_buffer(tx, rx, sizeof(tx));
        spi_deselect();

        loopback_ok = (memcmp(tx, rx, sizeof(tx)) == 0);
    }

    while (1) { }
}
