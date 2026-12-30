/**
 * @file main.c
 * @brief Find devices on the I2C bus
 */

#include "i2c_drv.h"

volatile bool found[128];   /* inspect in the debugger */

int main(void)
{
    i2c_init();

    for (uint8_t addr = 0x08; addr <= 0x77; addr++)
    {
        found[addr] = i2c_start(addr, false);
        i2c_stop();
    }

    while (1) { }
}
