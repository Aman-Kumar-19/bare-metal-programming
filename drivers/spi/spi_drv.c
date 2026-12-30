#include "spi_drv.h"
#include <pic32cx1025sg61128.h>

#define SPI_REF_FREQ    48000000UL   /* GCLK0 */
#define SPI_PORT        0            /* PORTA */
#define SPI_MOSI_PIN    4
#define SPI_SCK_PIN     5
#define SPI_CS_PIN      6
#define SPI_MISO_PIN    7

#define SPIM            (SERCOM0_REGS->SPIM)

static void spi_clock_init(void)
{
    MCLK_REGS->MCLK_APBAMASK |= MCLK_APBAMASK_SERCOM0_Msk;

    GCLK_REGS->GCLK_PCHCTRL[SERCOM0_GCLK_ID_CORE] =
        GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN_Msk;
    while (!(GCLK_REGS->GCLK_PCHCTRL[SERCOM0_GCLK_ID_CORE] & GCLK_PCHCTRL_CHEN_Msk));
}

static void spi_pins_init(void)
{
    /* CS idles high, driven by software */
    PORT_REGS->GROUP[SPI_PORT].PORT_OUTSET = (1u << SPI_CS_PIN);
    PORT_REGS->GROUP[SPI_PORT].PORT_DIRSET = (1u << SPI_CS_PIN);

    /* PA04 (even) and PA05 (odd) share one PMUX register */
    PORT_REGS->GROUP[SPI_PORT].PORT_PMUX[SPI_MOSI_PIN >> 1] =
        PORT_PMUX_PMUXE(MUX_PA04D_SERCOM0_PAD0) |
        PORT_PMUX_PMUXO(MUX_PA05D_SERCOM0_PAD1);

    /* PA07 is odd, keep the even half (PA06) */
    PORT_REGS->GROUP[SPI_PORT].PORT_PMUX[SPI_MISO_PIN >> 1] =
        (PORT_REGS->GROUP[SPI_PORT].PORT_PMUX[SPI_MISO_PIN >> 1] & 0x0Fu) |
        PORT_PMUX_PMUXO(MUX_PA07D_SERCOM0_PAD3);

    PORT_REGS->GROUP[SPI_PORT].PORT_PINCFG[SPI_MOSI_PIN] |= PORT_PINCFG_PMUXEN_Msk;
    PORT_REGS->GROUP[SPI_PORT].PORT_PINCFG[SPI_SCK_PIN]  |= PORT_PINCFG_PMUXEN_Msk;
    PORT_REGS->GROUP[SPI_PORT].PORT_PINCFG[SPI_MISO_PIN] |= PORT_PINCFG_PMUXEN_Msk;
}

bool spi_init(uint32_t clock_hz, spi_mode_t mode)
{
    /* f_sck = f_ref / (2 * (BAUD + 1)), BAUD is 8 bits */
    if (clock_hz == 0u || clock_hz > SPI_REF_FREQ / 2u)
        return false;

    /* Round BAUD up so the clock never exceeds the request */
    uint32_t divider = (SPI_REF_FREQ / 2u + clock_hz - 1u) / clock_hz;
    if (divider > 256u)
        return false;

    spi_clock_init();
    spi_pins_init();

    SPIM.SERCOM_CTRLA = SERCOM_SPIM_CTRLA_SWRST_Msk;
    while (SPIM.SERCOM_SYNCBUSY & SERCOM_SPIM_SYNCBUSY_SWRST_Msk);

    uint32_t ctrla = SERCOM_SPIM_CTRLA_MODE_SPI_MASTER |
                     SERCOM_SPIM_CTRLA_DOPO(0) |   /* MOSI PAD0, SCK PAD1 */
                     SERCOM_SPIM_CTRLA_DIPO(3);    /* MISO PAD3 */

    if (mode == SPI_MODE_1 || mode == SPI_MODE_3)
        ctrla |= SERCOM_SPIM_CTRLA_CPHA_Msk;
    if (mode == SPI_MODE_2 || mode == SPI_MODE_3)
        ctrla |= SERCOM_SPIM_CTRLA_CPOL_Msk;

    SPIM.SERCOM_CTRLA = ctrla;                     /* MSB first, 8-bit */

    SPIM.SERCOM_CTRLB = SERCOM_SPIM_CTRLB_RXEN_Msk;
    while (SPIM.SERCOM_SYNCBUSY & SERCOM_SPIM_SYNCBUSY_CTRLB_Msk);

    SPIM.SERCOM_BAUD = (uint8_t)(divider - 1u);

    SPIM.SERCOM_CTRLA |= SERCOM_SPIM_CTRLA_ENABLE_Msk;
    while (SPIM.SERCOM_SYNCBUSY & SERCOM_SPIM_SYNCBUSY_ENABLE_Msk);

    return true;
}

void spi_select(void)
{
    PORT_REGS->GROUP[SPI_PORT].PORT_OUTCLR = (1u << SPI_CS_PIN);
}

void spi_deselect(void)
{
    PORT_REGS->GROUP[SPI_PORT].PORT_OUTSET = (1u << SPI_CS_PIN);
}

uint8_t spi_transfer(uint8_t data)
{
    while (!(SPIM.SERCOM_INTFLAG & SERCOM_SPIM_INTFLAG_DRE_Msk));
    SPIM.SERCOM_DATA = data;

    /* RXC means the whole byte has been shifted out and in */
    while (!(SPIM.SERCOM_INTFLAG & SERCOM_SPIM_INTFLAG_RXC_Msk));
    return (uint8_t)SPIM.SERCOM_DATA;
}

void spi_transfer_buffer(const uint8_t *tx, uint8_t *rx, size_t len)
{
    for (size_t i = 0; i < len; i++)
    {
        uint8_t in = spi_transfer(tx ? tx[i] : 0xFFu);

        if (rx)
            rx[i] = in;
    }
}
