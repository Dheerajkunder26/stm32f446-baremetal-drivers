#include <stdint.h>
#include "clock.h"
#include "gpio.h"
#include "NVIC.h"



#define BUTTON_IRQ    40u        /* EXTI15_10 */
#define DEBOUNCE_MS   50u

volatile uint32_t press_count;
static   uint32_t last_press_ms;
volatile uint32_t data_var = 0x12345678;
volatile uint32_t bss_var;
volatile int      clk_status;
volatile uint32_t ms_ticks;


/* ---- Interrupt handlers (strong definitions override the weak aliases) ---- */
void SysTick_Handler(void)
{
    ms_ticks++;
}


/* ---- Init functions ---- */
static void systick_init(void)
{
    STK_LOAD = (SYSCLK_HZ / 1000u) - 1u;            /* 1 ms at 180 MHz */
    STK_VAL  = 0;
    STK_CTRL = 7u;                                  /* ENABLE | TICKINT | CLKSOURCE */
    SHPR3_SYSTICK = (uint8_t)(1u << 4);             /* priority 1: above the button */
}

static void delay_ms(uint32_t ms)
{
    uint32_t start = ms_ticks;
    while ((ms_ticks - start) < ms) { }
}


int main(void)
{

    clk_status = clock_init();
    systick_init();
    GPIO_Config led = {
        .Pin = 5,
        .Mode = GPIO_OUTPUT,
        .Output_Type = GPIO_PUSH_PULL,
        .Speed = LOW_SPEED,
        .Pull_Up_Down = GPIO_NO_PULL_UP_DOWN,
        .Alter = 0
    };

    if (gpio_init(GPIOA, &led) != GPIO_OK) {
        while (1) { }
    }

    while (1) {
        gpio_toggle(GPIOA, led.Pin);
        delay_ms(500);
        
    }
}