#ifndef CAN_DRV_H
#define CAN_DRV_H

#include <stdint.h>
#include <stdbool.h>

/*
 * CAN0, classic CAN, 11-bit IDs, 500 kbit/s from a 48 MHz GCLK0
 *   PA22 -> CAN0 TX
 *   PA23 -> CAN0 RX
 * An external CAN transceiver is needed to reach a real bus.
 */

typedef struct
{
    uint16_t id;        /* 11-bit identifier */
    uint8_t  len;       /* 0 to 8 */
    uint8_t  data[8];
} can_frame_t;

/*
 * loopback: true = internal loopback, no transceiver needed
 * filter_id, filter_mask: a frame is accepted when
 *     (rx_id & filter_mask) == (filter_id & filter_mask)
 */
bool can_init(bool loopback, uint16_t filter_id, uint16_t filter_mask);

/* Queue a frame. false if the frame is invalid or the queue is full. */
bool can_send(const can_frame_t *frame);

/* Take one received frame. false if there is none. */
bool can_receive(can_frame_t *frame);

/* True after too many errors; call can_init() again to recover */
bool can_bus_off(void);

#endif /* CAN_DRV_H */
