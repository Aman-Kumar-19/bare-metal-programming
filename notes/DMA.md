# 🚚 DMA Basics

The DMA controller (DMAC) moves data without the CPU copying each item.

---

## 🧩 Terms

| Term | Meaning |
|------|---------|
| Beat | One transfer (byte, half-word or word) |
| Block | A number of beats |
| Descriptor | Source, destination, count and next descriptor |
| Trigger | The event that starts a transfer |

With address increment enabled, the DMAC expects the **end** address, not the start.

---

## 📋 Memory-to-Memory Copy

```c
#include <pic32cx1025sg61128.h>
#include <stdint.h>

static dmac_descriptor_registers_t desc __attribute__((aligned(16)));
static dmac_descriptor_registers_t wrb  __attribute__((aligned(16)));

/* words must be 1..65535 */
void dma_copy(uint32_t *dst, const uint32_t *src, uint16_t words)
{
    MCLK_REGS->MCLK_AHBMASK |= MCLK_AHBMASK_DMAC_Msk;

    DMAC_REGS->DMAC_BASEADDR = (uint32_t)&desc;
    DMAC_REGS->DMAC_WRBADDR  = (uint32_t)&wrb;
    DMAC_REGS->DMAC_CTRL     = DMAC_CTRL_DMAENABLE_Msk | DMAC_CTRL_LVLEN0_Msk;

    desc.DMAC_BTCTRL = DMAC_BTCTRL_VALID_Msk | DMAC_BTCTRL_BEATSIZE_WORD |
                       DMAC_BTCTRL_SRCINC_Msk | DMAC_BTCTRL_DSTINC_Msk;
    desc.DMAC_BTCNT    = words;
    desc.DMAC_SRCADDR  = (uint32_t)(src + words);
    desc.DMAC_DSTADDR  = (uint32_t)(dst + words);
    desc.DMAC_DESCADDR = 0u;

    /* One trigger moves the whole block */
    DMAC_REGS->CHANNEL[0].DMAC_CHCTRLA   = DMAC_CHCTRLA_TRIGACT_BLOCK;
    DMAC_REGS->CHANNEL[0].DMAC_CHINTFLAG = DMAC_CHINTFLAG_TCMPL_Msk | DMAC_CHINTFLAG_TERR_Msk;
    DMAC_REGS->CHANNEL[0].DMAC_CHCTRLA  |= DMAC_CHCTRLA_ENABLE_Msk;
    __DSB();
    DMAC_REGS->DMAC_SWTRIGCTRL = DMAC_SWTRIGCTRL_SWTRIG0_Msk;

    while (!(DMAC_REGS->CHANNEL[0].DMAC_CHINTFLAG &
             (DMAC_CHINTFLAG_TCMPL_Msk | DMAC_CHINTFLAG_TERR_Msk))) { }
}
```

The function waits to keep the example short. Real code would use the transfer-complete interrupt, and check `TERR`.

For a peripheral-triggered transfer, see [`ADC_POLLING_VS_DMA.md`](ADC_POLLING_VS_DMA.md).

---

## 🐞 Common Traps

* Descriptors not 16-byte aligned
* Buffer is a local variable and goes out of scope during the transfer
* CPU changes a buffer while the DMAC is using it
* Start address given where the end address is expected
