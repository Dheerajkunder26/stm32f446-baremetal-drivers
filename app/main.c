#include <stdint.h>
#include "clock.h"
#include "gpio.h"

#define REG(a) (*(volatile uint32_t *)(a))

/* ---- RCC (RM0390) ---- */
#define RCC_AHB1ENR   REG(0x40023830u)
#define RCC_APB2ENR   REG(0x40023844u)

#define GPIOA_MODER   REG(0x40020000u) // LED 
#define GPIOB_MODER   REG(0x40020800u)
#define GPIOA_ODR     REG(0x40020014u) // SET AS O/P
#define GPIOC_MODER   REG(0x40020800u) // BUTTON
#define GPIOA_BSRR   REG(0x40020018u) // sets corresponding to ODR bit
#define GPIOB_BSRR   REG(0x40020818u)

/* ---- SYSCFG / EXTI (RM0390) ---- */
#define SYSCFG_EXTICR4  REG(0x40013800u + 0x14u) // Set External Interuppt config
#define EXTI_IMR        REG(0x40013C00u + 0x00u) //Interrupt mask register
#define EXTI_FTSR       REG(0x40013C00u + 0x0Cu) //Falling trigger selection register 
#define EXTI_PR         REG(0x40013C00u + 0x14u) //Pending register

/* ---- SysTick (PM0214 section 4.5, ST names) ---- */
#define STK_CTRL      REG(0xE000E010u) //SysTick control and status register
#define STK_LOAD      REG(0xE000E014u) //SysTick reload value register 
#define STK_VAL       REG(0xE000E018u) //SysTick current value register

/* ---- NVIC / SCB (PM0214) ---- */
#define NVIC_ISER(n)  REG(0xE000E100u + 4u * (n)) //Interrupt set-enable register 
#define NVIC_IPR(irq) (*(volatile uint8_t *)(0xE000E400u + (irq))) //Interrupt priority register
#define SHPR3_SYSTICK (*(volatile uint8_t *)0xE000ED23u)   /* System handler priority register 3  SysTick priority byte */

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

static void led_init(void)
{
    RCC_AHB1ENR |= (1u << 0);                       /* GPIOA clock */
    (void)RCC_AHB1ENR;
    GPIOA_MODER = (GPIOA_MODER & ~(3u << 10)) | (1u << 10);   /* PA5 output */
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