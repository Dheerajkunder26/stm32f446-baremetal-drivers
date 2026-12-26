#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdlib.h>
#include "clock.h"
#include "gpio.h"

#define UART_WAIT_FOREVER  0xFFFFFFFFu


typedef enum {
    UART_ID_1 = 0,          /* USART1: PA9 TX, PA10 RX, APB2 */
    UART_ID_2 = 1           /* USART2: PA2 TX, PA3 RX, APB1 (ST-LINK virtual COM port) */
} uart_id;

/* Return codes */
typedef enum {
    UART_OK          =  0,
    UART_ERR_PARAM   = -1,  /* bad id, null pointer, impossible baud rate */
    UART_ERR_TIMEOUT = -2,  /* a flag never came */
    UART_ERR_RX      = -3   /* byte received with an overrun, framing, noise or parity error */
} uart_status;

/* Error counters since init */
typedef struct uart_errors_t
{
    uint32_t overrun;
    uint32_t framing;
    uint32_t noise;
    uint32_t parity;
} uart_errors;

typedef struct USART_Reg_t
{
    volatile uint32_t SR, DR, BRR, CR1, CR2, CR3, GTPR;
} USART_Reg;

/* One row of hardware details per UART, so the code never needs if (id == 1) */
typedef struct uart_hw_t
{
    USART_Reg         *regs;
    volatile uint32_t *rcc_en_reg;
    uint32_t           rcc_en_bit;
    uint32_t           pclk_hz;
    GPIO_Reg          *port;
    uint8_t            tx_pin;
    uint8_t            rx_pin;
    uint8_t            af;
    uint8_t            irq;  
} uart_hw;


static const uart_hw hw[2] = 
{
    /* USART1: APB2, PA9 TX, PA10 RX, AF7, IRQ */
    { (USART_Reg *)0x40011000u, (volatile uint32_t *)0x40023844u,  4u, PCLK2_HZ, GPIOA,  9u, 10u, 7u , 37u},
    /* USART2: APB1, PA2 TX, PA3 RX, AF7,IRQ */
    { (USART_Reg *)0x40004400u, (volatile uint32_t *)0x40023840u, 17u, PCLK1_HZ, GPIOA,  2u,  3u, 7u, 38u },
};

/* RM0390 USART_SR */
#define SR_PE    (1u << 0)
#define SR_FE    (1u << 1)
#define SR_NF    (1u << 2)
#define SR_ORE   (1u << 3)
#define SR_RXNE  (1u << 5)
#define SR_TC    (1u << 6)
#define SR_TXE   (1u << 7)

/* RM0390 USART_CR1 */
#define CR1_RE   (1u << 2)
#define CR1_TE   (1u << 3)
#define CR1_UE   (1u << 13)
#define CR1_RXNEIE   (1u << 5)
#define CR1_TXNEIE   (1u << 7)

_Static_assert(sizeof(USART_Reg) == 0x1Cu, "USART_Reg layout wrong");



/* Setup */
uart_status uart_init(uart_id id, uint32_t baud);

/* Transmit */
uart_status uart_putc(uart_id id, uint8_t c);
uart_status uart_write(uart_id id, const uint8_t *buf, uint32_t len);
uart_status uart_puts(uart_id id, const char *s);
uart_status uart_flush(uart_id id);                 /* wait until the last frame has left (TC) */

/* Receive */
uart_status uart_getc(uart_id id, uint8_t *out, uint32_t timeout_ms);
int         uart_rx_ready(uart_id id);              /* 1 if a byte is waiting, 0 if not, -1 bad id */

/* Diagnostics */
void        uart_get_errors(uart_id id, uart_errors *out);
uint32_t    uart_actual_baud(uart_id id);           /* real baud from the BRR in use (0 if not initialised) */

#endif