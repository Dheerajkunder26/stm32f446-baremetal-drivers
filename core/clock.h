#ifndef CLOCK_H
#define CLOCK_H
#include "gpio.h"

int  clock_init(void);       /* 0 = OK, negative = which step timed out */
void clock_mco1_out(void);   /* HSE/5 = 1.6 MHz on PA8 */


#define SYSCLK_HZ 180000000u

/* ---- SysTick (PM0214 section 4.5, ST names) ---- */
#define STK_CTRL      REG(0xE000E010u) //SysTick control and status register
#define STK_LOAD      REG(0xE000E014u) //SysTick reload value register 
#define STK_VAL       REG(0xE000E018u) //SysTick current value register





#endif