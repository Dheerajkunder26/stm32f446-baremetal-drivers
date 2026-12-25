#ifndef CLOCK_H
#define CLOCK_H
#include "gpio.h"

int  clock_init(void);       /* 0 = OK, negative = which step timed out */
void clock_mco1_out(void);   /* HSE/5 = 1.6 MHz on PA8 */


#define SYSCLK_HZ 180000000u
#define PCLK1_HZ  45000000u    /* APB1: SYSCLK / 4 */
#define PCLK2_HZ  90000000u    /* APB2: SYSCLK / 2 */






#endif