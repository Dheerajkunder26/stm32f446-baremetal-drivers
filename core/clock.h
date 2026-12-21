#ifndef CLOCK_H
#define CLOCK_H

int  clock_init(void);       /* 0 = OK, negative = which step timed out */
void clock_mco1_out(void);   /* HSE/5 = 1.6 MHz on PA8 */

#define SYSCLK_HZ 180000000u

#endif