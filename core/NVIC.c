#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "NVIC.h"


volatile uint32_t press_count;
static   uint32_t last_press_ms;
volatile uint32_t data_var = 0x12345678;
volatile uint32_t bss_var;
volatile int      clk_status;
volatile uint32_t ms_ticks;

#define BUTTON_IRQ    40u        /* EXTI15_10 */
#define DEBOUNCE_MS   50u

static void nvic_enable(uint32_t irq)
{
    NVIC_ISER(irq >> 5) = 1u << (irq & 31u); // address is 104 so it start from 5 bit and then shift left by 8 bits to enable the interrupt which is 13
}

static void nvic_set_priority(uint32_t irq, uint8_t prio)   /* prio 0..15, 0 = most urgent */
{
    NVIC_IPR(irq) = (uint8_t)(prio << 4);                    /* only the top 4 bits are used */
}


void EXTI15_10_IRQHandler(void)
{
    if (EXTI_PR & (1u << 13)) {
        EXTI_PR = (1u << 13);                       /* clear pending: write 1 */

        if ((ms_ticks - last_press_ms) >= DEBOUNCE_MS) {
            last_press_ms = ms_ticks;
            press_count++;
            GPIOA_ODR ^= (1u << 5);                 /* toggle LD2 */
        }
    }
}