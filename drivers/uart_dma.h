#ifndef UART_DMA_H
#define UART_DMA_H
#include <stdint.h>
#include "uart.h"
#include "gpio.h"

#define DMA1_BASE        0x40026000u
#define DMA_HISR         REG(DMA1_BASE + 0x04u)
#define DMA_HIFCR        REG(DMA1_BASE + 0x0Cu)

#define DMA_STREAM_BASE(n)  (DMA1_BASE + 0x10u + ((uint32_t)(n) * 0x18u))
#define DMA_SxCR(n)      REG(DMA_STREAM_BASE(n) + 0x00u)
#define DMA_SxNDTR(n)    REG(DMA_STREAM_BASE(n) + 0x04u)
#define DMA_SxPAR(n)     REG(DMA_STREAM_BASE(n) + 0x08u)
#define DMA_SxM0AR(n)    REG(DMA_STREAM_BASE(n) + 0x0Cu)

#define SxCR_EN          (1u << 0)
#define SxCR_TCIE        (1u << 4)
#define SxCR_DIR_M2P     (1u << 6)      /* memory-to-peripheral */
#define SxCR_MINC        (1u << 10)
#define SxCR_CHSEL(ch)   ((uint32_t)(ch) << 25)

#define AHB1ENR_DMA1EN  (1u << 21)  

#define CR3_DMAT         (1u << 7)

#define USART2_BASE      0x40004400u
#define USART2_DR        (USART2_BASE + 0x04u)
#define USART2_CR3       REG(USART2_BASE + 0x14u)

/* USART2 TX: DMA1 Stream 6 Channel 4. VERIFY against RM0390 before trusting. */
#define TX_STREAM        6u
#define TX_CHANNEL       4u
#define DMA1_STREAM6_IRQ 17u


/* Starts a DMA transmit of len bytes from buf. Non-blocking: returns immediately.
   buf must stay valid until the transfer completes (check uart_dma_tx_busy). */
uart_status uart_dma_write(uart_id id, const uint8_t *buf, uint32_t len);
int         uart_dma_tx_busy(uart_id id);     /* 1 = still sending */

#endif