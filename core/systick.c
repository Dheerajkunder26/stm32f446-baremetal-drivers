#include "systick.h"
#include "clock.h"
#include "NVIC.h"

#define REG(a)  (*(volatile uint32_t *)(a))

/* PM0214 section 4.5: SysTick registers (ARM calls them SYST_CSR, SYST_RVR, SYST_CVR) */
#define STK_CTRL   REG(0xE000E010u)
#define STK_LOAD   REG(0xE000E014u)
#define STK_VAL    REG(0xE000E018u)

#define STK_CTRL_ENABLE   (1u << 0)
#define STK_CTRL_TICKINT  (1u << 1)
#define STK_CTRL_CLKSRC   (1u << 2)       /* 1 = processor clock */

static volatile uint32_t ms_ticks;        /* changed by the interrupt, read by main */

/* Runs every 1 ms. The name replaces the weak alias in startup.c */
void SysTick_Handler(void)
{
    ms_ticks++;
}

void systick_init(void)
{
    STK_LOAD = (SYSCLK_HZ / 1000u) - 1u;                  /* 179999: 180000 cycles = 1 ms */
    STK_VAL  = 0u;                                        /* clear the counter */
    (void)nvic_set_system_priority(EXC_SYSTICK, 1u);      /* priority before enabling */
    STK_CTRL = STK_CTRL_ENABLE | STK_CTRL_TICKINT | STK_CTRL_CLKSRC;
}

uint32_t millis(void)
{
    return ms_ticks;                                      /* one aligned 32-bit read: atomic */
}

void delay_ms(uint32_t ms)
{
    uint32_t start = millis();

    while ((millis() - start) < ms) {
        /* wait */
    }
}