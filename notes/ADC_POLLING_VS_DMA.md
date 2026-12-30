# 📈 ADC: Polling vs DMA

Reading analog signals on the **PIC32CX1025SG61128**, first with the CPU waiting, then with the DMA controller doing the copying.

Example input: **PA02 = ADC0 AIN0**, 12-bit, VDDANA as reference. GCLK0 is assumed to be 48 MHz.

---

## 🧭 What the ADC Does

It converts a voltage into a number:

```
result = Vin / Vref × 4095        (12-bit, single-ended)
```

With `Vref = 3.3 V`, one step is about **0.8 mV**.

| Term | Meaning |
|------|---------|
| Sampling time | Time the input charges the internal capacitor |
| Conversion time | Time to turn that sample into bits |
| `RESRDY` | Flag: a new result is ready |
| Free-running | A new conversion starts when the previous one ends |

Here the ADC clock is 48 MHz / 4 = **12 MHz**. One result takes 5 sampling + 12 conversion cycles, about **1.4 µs**.

---

## ⚙️ Common Setup

```c
#include <pic32cx1025sg61128.h>
#include <stdint.h>
#include <stdbool.h>

static void adc_sync(void)
{
    while (ADC0_REGS->ADC_SYNCBUSY) { }
}

void adc_init(void)
{
    /* Clocks: APB bus clock and GCLK0 for ADC0 */
    MCLK_REGS->MCLK_APBDMASK |= MCLK_APBDMASK_ADC0_Msk;
    GCLK_REGS->GCLK_PCHCTRL[ADC0_GCLK_ID] = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN_Msk;
    while (!(GCLK_REGS->GCLK_PCHCTRL[ADC0_GCLK_ID] & GCLK_PCHCTRL_CHEN_Msk)) { }

    /* PA02 to analog function B */
    PORT_REGS->GROUP[0].PORT_PMUX[1] =
        (PORT_REGS->GROUP[0].PORT_PMUX[1] & 0xF0u) | MUX_PA02B_ADC0_AIN0;
    PORT_REGS->GROUP[0].PORT_PINCFG[2] |= PORT_PINCFG_PMUXEN_Msk;

    ADC0_REGS->ADC_CTRLA = ADC_CTRLA_SWRST_Msk;
    adc_sync();

    /* Load factory calibration */
    uint32_t cal = SW0_FUSES_REGS->FUSES_SW0_WORD_0;
    ADC0_REGS->ADC_CALIB =
        ADC_CALIB_BIASCOMP((cal & FUSES_SW0_WORD_0_ADC0_BIASCOMP_Msk) >> FUSES_SW0_WORD_0_ADC0_BIASCOMP_Pos) |
        ADC_CALIB_BIASREFBUF((cal & FUSES_SW0_WORD_0_ADC0_BIASREFBUF_Msk) >> FUSES_SW0_WORD_0_ADC0_BIASREFBUF_Pos) |
        ADC_CALIB_BIASR2R((cal & FUSES_SW0_WORD_0_ADC0_BIASR2R_Msk) >> FUSES_SW0_WORD_0_ADC0_BIASR2R_Pos);

    ADC0_REGS->ADC_CTRLA     = ADC_CTRLA_PRESCALER_DIV4;
    ADC0_REGS->ADC_REFCTRL   = ADC_REFCTRL_REFSEL_INTVCC1;          /* VDDANA */
    ADC0_REGS->ADC_SAMPCTRL  = ADC_SAMPCTRL_SAMPLEN(4);             /* 5 cycles */
    ADC0_REGS->ADC_INPUTCTRL = ADC_INPUTCTRL_MUXPOS_AIN0 | ADC_INPUTCTRL_MUXNEG_AVSS;
    ADC0_REGS->ADC_CTRLB     = ADC_CTRLB_RESSEL_12BIT;
    adc_sync();

    ADC0_REGS->ADC_CTRLA |= ADC_CTRLA_ENABLE_Msk;
    adc_sync();
}
```

---

## 1️⃣ Polling

The CPU starts a conversion and waits for the flag.

```c
uint16_t adc_read(void)
{
    ADC0_REGS->ADC_SWTRIG = ADC_SWTRIG_START_Msk;
    while (!(ADC0_REGS->ADC_INTFLAG & ADC_INTFLAG_RESRDY_Msk)) { }
    return ADC0_REGS->ADC_RESULT;      /* reading clears RESRDY */
}
```

✅ Simple and easy to debug
❌ CPU does nothing else while waiting
❌ Sample spacing depends on what the code is doing

---

## 2️⃣ DMA

The ADC raises `RESRDY`, and the DMA controller copies the result to SRAM. The CPU is not involved until the buffer is full.

```
ADC0 RESULT ──(trigger: RESRDY)──► DMAC channel 0 ──► buffer[] in SRAM
```

```c
#define ADC_SAMPLES 64u

/* The DMAC needs both areas to be 16-byte aligned */
static dmac_descriptor_registers_t dma_desc __attribute__((aligned(16)));
static dmac_descriptor_registers_t dma_wrb  __attribute__((aligned(16)));
volatile uint16_t adc_buffer[ADC_SAMPLES];

void adc_dma_init(void)
{
    MCLK_REGS->MCLK_AHBMASK |= MCLK_AHBMASK_DMAC_Msk;

    DMAC_REGS->DMAC_BASEADDR = (uint32_t)&dma_desc;
    DMAC_REGS->DMAC_WRBADDR  = (uint32_t)&dma_wrb;
    DMAC_REGS->DMAC_CTRL     = DMAC_CTRL_DMAENABLE_Msk | DMAC_CTRL_LVLEN0_Msk;

    /* One beat for each RESRDY trigger */
    DMAC_REGS->CHANNEL[0].DMAC_CHCTRLA =
        DMAC_CHCTRLA_TRIGSRC(ADC0_DMAC_ID_RESRDY) | DMAC_CHCTRLA_TRIGACT_BURST;

    dma_desc.DMAC_BTCTRL = DMAC_BTCTRL_VALID_Msk |
                           DMAC_BTCTRL_BEATSIZE_HWORD |
                           DMAC_BTCTRL_DSTINC_Msk;
    dma_desc.DMAC_BTCNT    = ADC_SAMPLES;
    dma_desc.DMAC_SRCADDR  = (uint32_t)&ADC0_REGS->ADC_RESULT;
    /* With increment enabled, DMAC expects the END address */
    dma_desc.DMAC_DSTADDR  = (uint32_t)&adc_buffer[ADC_SAMPLES];
    dma_desc.DMAC_DESCADDR = 0u;                 /* stop after one block */
}

void adc_dma_start(void)
{
    DMAC_REGS->CHANNEL[0].DMAC_CHINTFLAG = DMAC_CHINTFLAG_TCMPL_Msk;
    DMAC_REGS->CHANNEL[0].DMAC_CHCTRLA  |= DMAC_CHCTRLA_ENABLE_Msk;

    ADC0_REGS->ADC_CTRLB |= ADC_CTRLB_FREERUN_Msk;
    adc_sync();
    ADC0_REGS->ADC_SWTRIG = ADC_SWTRIG_START_Msk;
}

bool adc_dma_done(void)
{
    if (!(DMAC_REGS->CHANNEL[0].DMAC_CHINTFLAG & DMAC_CHINTFLAG_TCMPL_Msk))
        return false;

    /* Stop free-running so polling works again */
    ADC0_REGS->ADC_CTRLB &= (uint16_t)~ADC_CTRLB_FREERUN_Msk;
    adc_sync();
    ADC0_REGS->ADC_SWTRIG = ADC_SWTRIG_FLUSH_Msk;
    adc_sync();
    return true;
}
```

### Using It

```c
int main(void)
{
    adc_init();
    adc_dma_init();

    volatile uint16_t one = adc_read();   /* polling */
    (void)one;

    adc_dma_start();
    while (!adc_dma_done())
    {
        /* CPU is free for other work here */
    }

    while (1) { }                         /* inspect adc_buffer in the debugger */
}
```

---

## ⚖️ Which One?

| | Polling | DMA |
|---|---------|-----|
| CPU load | Busy while waiting | Free during transfer |
| Setup | Few lines | Descriptor, channel, trigger |
| Fast sampling | Easy to miss samples | Handles it |
| Good for | Occasional reads (temperature, battery) | Streams (current, vibration, audio) |

For a fixed sampling rate, trigger each conversion from a timer through the Event System instead of free-running.

---

## 🐞 Debugging Checklist

| Symptom | Check |
|---------|-------|
| `RESRDY` never sets | APB clock, GCLK channel, `ENABLE` bit |
| Reading stuck near 0 or 4095 | Pin mux, reference, input voltage range |
| Noisy readings | Longer `SAMPLEN`, averaging, grounding |
| DMA buffer stays empty | `TRIGSRC`, `DMAENABLE`, level enable, `VALID` bit |
| Data lands before the buffer | `DSTADDR` set to the start instead of the end |

> Keep the input between 0 V and VDDANA.
