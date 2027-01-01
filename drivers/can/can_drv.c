#include "can_drv.h"
#include <pic32cx1025sg61128.h>

#define RX_COUNT    8u
#define TX_COUNT    4u
#define TIMEOUT     100000u

/* One 8-byte element: two header words and two data words */
typedef struct
{
    uint32_t w0;
    uint32_t w1;
    uint32_t data[2];
} can_element_t;

/* Message RAM must be in the first 64 KB of SRAM */
static volatile uint32_t    std_filter[1] __attribute__((aligned(4)));
static volatile can_element_t rx_fifo[RX_COUNT] __attribute__((aligned(4)));
static volatile can_element_t tx_fifo[TX_COUNT] __attribute__((aligned(4)));

static bool in_first_64k(const volatile void *p, uint32_t size)
{
    uint32_t start = (uint32_t)p;

    return start >= 0x20000000u && (start + size) <= 0x20010000u;
}

static bool wait_init(uint32_t expected)
{
    uint32_t timeout = TIMEOUT;

    while ((CAN0_REGS->CAN_CCCR & CAN_CCCR_INIT_Msk) != expected)
    {
        if (--timeout == 0u)
            return false;
    }
    return true;
}

static void can_clock_and_pins(void)
{
    MCLK_REGS->MCLK_AHBMASK |= MCLK_AHBMASK_CAN0_Msk;

    GCLK_REGS->GCLK_PCHCTRL[CAN0_GCLK_ID] = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN_Msk;
    while (!(GCLK_REGS->GCLK_PCHCTRL[CAN0_GCLK_ID] & GCLK_PCHCTRL_CHEN_Msk)) { }

    PORT_REGS->GROUP[0].PORT_PMUX[22 >> 1] =
        PORT_PMUX_PMUXE(MUX_PA22I_CAN0_TX) | PORT_PMUX_PMUXO(MUX_PA23I_CAN0_RX);
    PORT_REGS->GROUP[0].PORT_PINCFG[22] |= PORT_PINCFG_PMUXEN_Msk;
    PORT_REGS->GROUP[0].PORT_PINCFG[23] |= PORT_PINCFG_PMUXEN_Msk;
}

bool can_init(bool loopback, uint16_t filter_id, uint16_t filter_mask)
{
    if (!in_first_64k(std_filter, sizeof(std_filter)) ||
        !in_first_64k(rx_fifo, sizeof(rx_fifo)) ||
        !in_first_64k(tx_fifo, sizeof(tx_fifo)))
        return false;

    can_clock_and_pins();

    /* Enter configuration mode */
    CAN0_REGS->CAN_CCCR |= CAN_CCCR_INIT_Msk;
    if (!wait_init(CAN_CCCR_INIT_Msk))
        return false;
    CAN0_REGS->CAN_CCCR |= CAN_CCCR_CCE_Msk;

    /*
     * 48 MHz / 6 = 8 MHz, 16 time quanta per bit = 500 kbit/s
     * 1 (sync) + 13 (seg1) + 2 (seg2), sample point 87.5 %
     * Registers hold "value - 1"
     */
    CAN0_REGS->CAN_NBTP = CAN_NBTP_NBRP(5) | CAN_NBTP_NTSEG1(12) |
                          CAN_NBTP_NTSEG2(1) | CAN_NBTP_NSJW(1);

    /* One classic ID/mask filter, matches go to RX FIFO 0 */
    std_filter[0] = (2u << 30) |                            /* SFT: classic */
                    (1u << 27) |                            /* SFEC: FIFO 0 */
                    ((uint32_t)(filter_id & 0x7FFu) << 16) |
                    (filter_mask & 0x7FFu);

    CAN0_REGS->CAN_SIDFC = CAN_SIDFC_LSS(1) |
                           CAN_SIDFC_FLSSA((uint32_t)std_filter & 0xFFFFu);
    CAN0_REGS->CAN_GFC   = CAN_GFC_ANFS_REJECT | CAN_GFC_ANFE_REJECT;

    CAN0_REGS->CAN_RXF0C = CAN_RXF0C_F0S(RX_COUNT) |
                           CAN_RXF0C_F0SA((uint32_t)rx_fifo & 0xFFFFu);
    CAN0_REGS->CAN_RXESC = CAN_RXESC_F0DS_DATA8;

    CAN0_REGS->CAN_TXBC  = CAN_TXBC_TFQS(TX_COUNT) |
                           CAN_TXBC_TBSA((uint32_t)tx_fifo & 0xFFFFu);
    CAN0_REGS->CAN_TXESC = CAN_TXESC_TBDS_DATA8;

    if (loopback)
    {
        /* Internal loopback: test mode plus bus monitoring */
        CAN0_REGS->CAN_CCCR |= CAN_CCCR_TEST_Msk | CAN_CCCR_MON_Msk;
        CAN0_REGS->CAN_TEST |= CAN_TEST_LBCK_Msk;
    }
    else
    {
        CAN0_REGS->CAN_CCCR &= ~(CAN_CCCR_TEST_Msk | CAN_CCCR_MON_Msk);
    }

    /* Leave configuration mode */
    CAN0_REGS->CAN_CCCR &= ~CAN_CCCR_INIT_Msk;
    return wait_init(0u);
}

bool can_send(const can_frame_t *frame)
{
    if (frame->id > 0x7FFu || frame->len > 8u)
        return false;

    if (CAN0_REGS->CAN_TXFQS & CAN_TXFQS_TFQF_Msk)
        return false;

    uint32_t index = (CAN0_REGS->CAN_TXFQS & CAN_TXFQS_TFQPI_Msk) >> CAN_TXFQS_TFQPI_Pos;
    uint32_t data[2] = { 0u, 0u };

    for (uint32_t i = 0; i < frame->len; i++)
        data[i / 4u] |= (uint32_t)frame->data[i] << (8u * (i % 4u));

    tx_fifo[index].w0      = (uint32_t)frame->id << 18;
    tx_fifo[index].w1      = (uint32_t)frame->len << 16;
    tx_fifo[index].data[0] = data[0];
    tx_fifo[index].data[1] = data[1];

    __DSB();                                  /* RAM written before request */
    CAN0_REGS->CAN_TXBAR = 1u << index;
    return true;
}

bool can_receive(can_frame_t *frame)
{
    uint32_t status = CAN0_REGS->CAN_RXF0S;

    if ((status & CAN_RXF0S_F0FL_Msk) == 0u)
        return false;

    uint32_t index = (status & CAN_RXF0S_F0GI_Msk) >> CAN_RXF0S_F0GI_Pos;
    uint32_t dlc   = (rx_fifo[index].w1 >> 16) & 0xFu;

    frame->id  = (uint16_t)((rx_fifo[index].w0 >> 18) & 0x7FFu);
    frame->len = (uint8_t)(dlc > 8u ? 8u : dlc);

    uint32_t data[2] = { rx_fifo[index].data[0], rx_fifo[index].data[1] };

    for (uint32_t i = 0; i < 8u; i++)
        frame->data[i] = (uint8_t)(data[i / 4u] >> (8u * (i % 4u)));

    CAN0_REGS->CAN_RXF0A = CAN_RXF0A_F0AI(index);   /* free the slot */
    return true;
}

bool can_bus_off(void)
{
    return (CAN0_REGS->CAN_PSR & CAN_PSR_BO_Msk) != 0u;
}
