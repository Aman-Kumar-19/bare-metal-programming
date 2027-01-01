/**
 * @file main.c
 * @brief CAN internal loopback test
 */

#include <string.h>
#include "can_drv.h"

volatile bool loopback_ok;   /* inspect in the debugger */

int main(void)
{
    const can_frame_t tx = { .id = 0x123u, .len = 4u, .data = { 0xDE, 0xAD, 0xBE, 0xEF } };
    can_frame_t rx;

    if (can_init(true, 0x123u, 0x7FFu) && can_send(&tx))
    {
        for (uint32_t timeout = 1000000u; timeout > 0u; timeout--)
        {
            if (can_receive(&rx))
            {
                loopback_ok = rx.id == tx.id && rx.len == tx.len &&
                              memcmp(rx.data, tx.data, tx.len) == 0;
                break;
            }
        }
    }

    while (1) { }
}
