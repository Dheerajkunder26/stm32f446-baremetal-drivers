#include "uart_dma.h"
#include "uart.h"
#include "NVIC.h"
#include "gpio.h"
#include <stddef.h>

static volatile int tx_busy[2];  


uart_status uart_dma_write(uart_id id, const uint8_t *buf, uint32_t len)
{
    if((id != UART_ID_2)|| (buf == NULL) || (len == 0))
    {
        return UART_ERR_PARAM;
    }

    if(tx_busy[id])
    {
        return UART_ERR_TIMEOUT;

    }

    RCC_AHB1ENR |= AHB1ENR_DMA1EN;
    (void)RCC_AHB1ENR;


    DMA_SxCR(TX_STREAM) &= ~SxCR_EN; //Disable the USART2 in DMA
    while( DMA_SxCR(TX_STREAM) & SxCR_EN )
    {
        // stay in the loop till its disbaled
    }

    DMA_HIFCR = (1u << 21) | (1u << 20) | (1u << 19) | (1u << 18) | (1u << 16); // cler the flag for stream 6


    DMA_SxPAR(TX_STREAM) = USART2_DR; // USART2 DR MEMORY ADDRESS
    DMA_SxM0AR(TX_STREAM) = (uint32_t)buf; //Pheripheral address
    DMA_SxNDTR(TX_STREAM) = len;

    // Stream 6 ; Tx channel 4; DIR mem:pher(01); MINC : POINTER INCREMENTED : TC I/n enabled
    DMA_SxCR(TX_STREAM) = SxCR_CHSEL(TX_CHANNEL)|SxCR_DIR_M2P|SxCR_MINC|SxCR_TCIE;

    nvic_set_priority(DMA1_STREAM6_IRQ, 6u);
    nvic_enable(DMA1_STREAM6_IRQ);

    USART2_CR3 |= CR3_DMAT;

    tx_busy[id] = 1;
    DMA_SxCR(TX_STREAM) |= SxCR_EN;      /* start */

    return UART_OK;

}



int uart_dma_tx_busy(uart_id id)
{
    if (id != UART_ID_2) { return 0; }
    return tx_busy[id];
}


void DMA1_Stream6_IRQHandler(void)
{
    if (DMA_HISR & (1u << 21)) 
    {         /* TCIF6 bit position: VERIFY in RM0390 */
        DMA_HIFCR = (1u << 21);          /* clear it: write 1 */
        DMA_SxCR(TX_STREAM) &= ~SxCR_EN; /* stream disables itself, but be explicit */
        tx_busy[UART_ID_2] = 0;
    }
}