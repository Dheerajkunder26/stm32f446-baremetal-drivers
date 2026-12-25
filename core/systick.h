#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

void     systick_init(void);          /* start the 1 ms tick */
uint32_t millis(void);                /* milliseconds since systick_init() */
void     delay_ms(uint32_t ms);       /* busy-wait for ms milliseconds */

#endif