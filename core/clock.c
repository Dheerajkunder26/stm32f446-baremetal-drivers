#include <stdint.h>
#include "clock.h"

#define REG(addr) (*(volatile uint32_t *)(addr)) // Macro used to access memory-mapped registers

/* RCC */
#define RCC_BASE     0x40023800u
#define RCC_CR       REG(RCC_BASE + 0x00)
#define RCC_PLLCFGR  REG(RCC_BASE + 0x04)
#define RCC_CFGR     REG(RCC_BASE + 0x08)
#define RCC_AHB1ENR  REG(RCC_BASE + 0x30)
#define RCC_APB1ENR  REG(RCC_BASE + 0x40)

#define CR_HSEON   (1u << 16)
#define CR_HSERDY  (1u << 17)
#define CR_HSEBYP  (1u << 18)
#define CR_PLLON   (1u << 24)
#define CR_PLLRDY  (1u << 25)

/* PWR */
#define PWR_CR       REG(0x40007000u + 0x00)
#define PWR_CSR      REG(0x40007000u + 0x04)
#define PWR_VOS_S1   (3u << 14)
#define PWR_ODEN     (1u << 16)
#define PWR_ODSWEN   (1u << 17)
#define PWR_ODRDY    (1u << 16)
#define PWR_ODSWRDY  (1u << 17)

/* FLASH */
#define FLASH_ACR    REG(0x40023C00u + 0x00)
#define ACR_LAT_5WS  5u
#define ACR_PRFTEN   (1u << 8)
#define ACR_ICEN     (1u << 9)
#define ACR_DCEN     (1u << 10)

/* PLL settings: 8 MHz / 4 * 180 / 2 = 180 MHz */
#define PLL_M 4u
#define PLL_N 180u
#define PLL_P 0u      /* 00 = /2 */
#define PLL_Q 7u
#define PLL_R 2u


// Wait for a register to have a specific value in its masked bits, with a timeout
// if it expires, return -1, otherwise return 0
static int wait_for(volatile uint32_t *reg, uint32_t mask, uint32_t val)
{
    uint32_t timeout = 200000u;
    while (((*reg) & mask) != val) {
        if (--timeout == 0u) {
            return -1;
        }
    }
    return 0;
}

int clock_init(void)
{
    /* 1. HSE in bypass mode (HSEBYP must be set while HSE is off) 
        - this inform the chips to use the external crystal */
    RCC_CR |= CR_HSEBYP;
    RCC_CR |= CR_HSEON;
    if (wait_for(&RCC_CR, CR_HSERDY, CR_HSERDY)) return -1;

    /* 2. Power interface clock + voltage scale 1 
        - seleect highest voltage scale vos =11 */
    RCC_APB1ENR |= (1u << 28);              /* PWREN */
    (void)RCC_APB1ENR;
    PWR_CR |= PWR_VOS_S1;

    /* 3. Configure and start the PLL (only while it is off) */
    RCC_PLLCFGR = (PLL_M << 0) | (PLL_N << 6) | (PLL_P << 16)
                | (1u << 22)                /* PLLSRC = HSE */
                | (PLL_Q << 24) | (PLL_R << 28);
    RCC_CR |= CR_PLLON;
    if (wait_for(&RCC_CR, CR_PLLRDY, CR_PLLRDY)) return -2;

    /* 4. Over-drive (needed above 168 MHz) */
    PWR_CR |= PWR_ODEN;
    if (wait_for(&PWR_CSR, PWR_ODRDY, PWR_ODRDY)) return -3;
    PWR_CR |= PWR_ODSWEN;
    if (wait_for(&PWR_CSR, PWR_ODSWRDY, PWR_ODSWRDY)) return -4;

    /* 5. Flash wait states + caches BEFORE raising the clock */
    FLASH_ACR = ACR_LAT_5WS | ACR_PRFTEN | ACR_ICEN | ACR_DCEN;
    if (wait_for(&FLASH_ACR, 0xFu, ACR_LAT_5WS)) return -5;

    /* 6. Prescalers: AHB /1, APB1 /4 (45 MHz), APB2 /2 (90 MHz) */
    RCC_CFGR = (RCC_CFGR & ~((0xFu << 4) | (7u << 10) | (7u << 13)))
             | (0x0u << 4) | (0x5u << 10) | (0x4u << 13);

    /* 7. Select PLL as system clock, wait for the status bits */
    RCC_CFGR = (RCC_CFGR & ~3u) | 2u;
    if (wait_for(&RCC_CFGR, 3u << 2, 2u << 2)) return -6;

    return 0;
}

void clock_mco1_out(void)
{
    RCC_AHB1ENR |= (1u << 0);
    (void)RCC_AHB1ENR;

    REG(0x40020000u + 0x00) = (REG(0x40020000u + 0x00) & ~(3u << 16)) | (2u << 16); /* PA8 AF */
    REG(0x40020000u + 0x24) &= ~(0xFu << 0);                                        /* AF0 */
    REG(0x40020000u + 0x08) |= (3u << 16);                                          /* high speed */

    RCC_CFGR = (RCC_CFGR & ~((3u << 21) | (7u << 24)))
             | (2u << 21)   /* MCO1 = HSE */
             | (7u << 24);  /* /5 */
}