#include <stdint.h>
#include "clock.h"
#include "gpio.h"
#include "NVIC.h"

#define DEBOUNCE_MS  50u

static volatile uint32_t press_count;
static uint32_t last_press_ms;
volatile uint32_t ms_ticks;

void SysTick_Handler(void)
{
    ms_ticks++;
}

static void systick_init(void)
{
    STK_LOAD = (SYSCLK_HZ / 1000u) - 1u;            /* 1 ms at 180 MHz */
    STK_VAL  = 0;
    STK_CTRL = 7u;                                  /* ENABLE | TICKINT | CLKSOURCE */
    SHPR3_SYSTICK = (uint8_t)(1u << 4);             /* priority 1: above the button */
}

/* The "handler" for the button: the driver calls this from the EXTI interrupt */
static void on_button(void)
{
    uint32_t now = ms_ticks;

    if ((now - last_press_ms) >= DEBOUNCE_MS) {
        last_press_ms = now;
        press_count++;
        gpio_toggle(GPIOA, 5);          /* toggle LD2 */
    }
}

/* Enable the button interrupt */
static int button_init(void)
{
    GPIO_Config btn = {
        .Pin   = 13,
        .Mode  = GPIO_INPUT,
        .Pull_Up_Down  = GPIO_NO_PULL_UP_DOWN            /* B1 has an external pull-up */
    };

    if (gpio_init(GPIOC, &btn) != GPIO_OK) {
        return -1;
    }

    if (gpio_irq_config(GPIOC, 13, GPIO_EDGE_FALLING, on_button) != GPIO_OK) {
        return -2;
    }

    return 0;
}

static int led_init(void)
{
    GPIO_Config led = {
        .Pin   = 5,
        .Mode  = GPIO_OUTPUT,
        .Output_Type = GPIO_PUSH_PULL,
        .Speed = LOW_SPEED,
        .Pull_Up_Down  = GPIO_NO_PULL_UP_DOWN
    };

    return (gpio_init(GPIOA, &led) == GPIO_OK) ? 0 : -1;
}

volatile int clk_status;
volatile int btn_status;

int main(void)
{
    clk_status = clock_init();
    systick_init();
    led_init();
    btn_status = button_init();       /* 0 = OK, check it in GDB */

    while (1) {
        __asm volatile ("wfi");
    }
}