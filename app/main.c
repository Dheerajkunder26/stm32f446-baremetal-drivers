#include <stdint.h>
#include "clock.h"
#include "gpio.h"
#include "NVIC.h"
#include "systick.h"
#include "uart.h"
#include "uart_dma.h"



/* Pick one demo: 0 = smoke test (tick once a second), 1 = echo */
//#define DEMO         1
#define DEMO           2           /* 0 = smoke test, 1 = echo, 2 = DMA TX test */
#define TERM         UART_ID_2          /* USART2 on PA2/PA3, ST-LINK virtual COM port */
#define BAUD         115200u
#define DEBOUNCE_MS  50u


#define DEMCR      (*(volatile uint32_t *)0xE000EDFCu)
#define DWT_CTRL   (*(volatile uint32_t *)0xE0001000u)
#define DWT_CYCCNT (*(volatile uint32_t *)0xE0001004u)
#define DEMCR_TRCENA    (1u << 24)
#define DWT_CTRL_CYCCNTENA (1u << 0)


static volatile uint32_t press_count;
static uint32_t last_press_ms;
volatile int      clk_status;
volatile int      uart_init_status;
volatile int      btn_status;




/* The "handler" for the button: the driver calls this from the EXTI interrupt */
static void on_button(void)
{
    uint32_t now = millis();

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

static void print_u32(uart_id id, uint32_t v)
{
    char buf[11];
    int  i = 10;

    buf[i] = '\0';
    if (v == 0u) {
        buf[--i] = '0';
    }
    while (v > 0u) {
        buf[--i] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    uart_puts(id, &buf[i]);
}


/* ---------- demos ---------- */

#if (DEMO == 0)
static void demo_smoke(void)
{
    uint32_t last = millis();
    uint32_t n = 0u;

    while (1) {
        if ((millis() - last) >= 1000u) {
            last += 1000u;
            uart_puts(TERM, "tick ");
            print_u32(TERM, n++);
            uart_puts(TERM, "\r\n");
        }
    }
}
#elif (DEMO ==1) 
static void demo_echo(void)
{
    uint8_t     c;
    uart_status st;
    uart_errors e;

    while (1) {
        st = uart_getc(TERM, &c, UART_WAIT_FOREVER);

        if (st == UART_OK) {
            if (c == '#') {                          /* '#' prints the error counters */
                uart_get_errors(TERM, &e);
                uart_puts(TERM, "\r\nORE=");  print_u32(TERM, e.overrun);
                uart_puts(TERM, " FE=");      print_u32(TERM, e.framing);
                uart_puts(TERM, " NF=");      print_u32(TERM, e.noise);
                uart_puts(TERM, "\r\n");
            } else if (c == '\r') {
                uart_puts(TERM, "\r\n");             /* Enter: new line */
            } else {
                uart_putc(TERM, c);                  /* echo */
            }
        } else if (st == UART_ERR_RX) {
            uart_putc(TERM, '?');                    /* a bad byte was dropped */
        }
    }
}

#else 
static void dwt_init(void)
{
    DEMCR |= DEMCR_TRCENA;
    DWT_CYCCNT = 0;
    DWT_CTRL |= DWT_CTRL_CYCCNTENA;
}
static void demo_dma_test(void)
{
    static const uint8_t msg[] = "DMA TX test\r\n";
    uint32_t c0, c1, c2, c3;

    dwt_init();

    /* interrupt-driven path */
    c0 = DWT_CYCCNT;
    uart_write(TERM, msg, sizeof(msg) - 1);
    c1 = DWT_CYCCNT;

    delay_ms(100);   /* let it fully drain before the next test */

    /* DMA path */
    c2 = DWT_CYCCNT;
    uart_dma_write(TERM, msg, sizeof(msg) - 1);
    c3 = DWT_CYCCNT;

    delay_ms(100);

    uart_puts(TERM, "uart_write call cycles: ");
    print_u32(TERM, c1 - c0);
    uart_puts(TERM, "\r\n");


    uart_puts(TERM, "uart_dma_write call cycles: ");
    print_u32(TERM, c3 - c2);
    uart_puts(TERM, "\r\n");

    while (1) { __asm volatile ("wfi"); }
}

#endif


int main(void)
{
    clk_status = clock_init();
    systick_init();
    led_init();
    uart_init_status = uart_init(TERM, BAUD);
    btn_status = button_init(); /* 0 = OK, check it in GDB */

    uart_puts(TERM, "\r\nboot ok, baud ");
    print_u32(TERM, uart_actual_baud(TERM)); /* 115089 for 115200 on APB1 */
    uart_puts(TERM, "\r\n");
    
 #if (DEMO == 0)
    demo_smoke();
 #elif(DEMO ==1)
    demo_echo();
#else 
    demo_dma_test();

#endif

    return 0;

    // while (1) {
    //     __asm volatile ("wfi");
    // }
}