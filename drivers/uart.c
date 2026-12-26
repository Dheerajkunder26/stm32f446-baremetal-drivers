#include <stdlib.h>
#include <stdbool.h>
#include "uart.h"
#include "uart_logic.h"
#include "gpio.h"
#include "clock.h"
#include "systick.h"
#include "ring_buffer.h"
#include "NVIC.h"



static uart_errors errors[2];
static uint32_t    brr_used[2];
static ringbuf rx_rb[2];
static ringbuf tx_rb[2];
/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*
Function :uart_status 
Checks for a particular SR Register for Infromtion(Tx/Rx ready and errors
and also wait for some time 
*/

static uart_status wait_flag(const USART_Reg *r, uint32_t mask, uint32_t timeout_ms)
{
  uint32_t start = millis();

  while((r->SR & mask) == 0)
  {
    if((timeout_ms != UART_WAIT_FOREVER) && ((millis()-start >=timeout_ms)))
    {

        return UART_ERR_TIMEOUT;
    }

  }
  return UART_OK;

}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*
Function : uart_init
Intializes UART Ports for Tx and Rx
*/

uart_status uart_init(uart_id id, uint32_t baud)
{

    uint32_t brr;
    GPIO_Config Transmission,Reception;
    const uart_hw *hw_config;

    if((id > 1) || (baud ==0 ))
    {
        return UART_ERR_PARAM;
    }
    // Assigns UART1/UART2
    hw_config = &hw[id];
    // Calculate BRR for sampling bits ( Mantissa + Div)
    brr = uart_calc_brr(hw_config->pclk_hz, baud);


    if(!uart_brr_valid(brr))
    {
        return UART_ERR_PARAM;
    }

    /* Intiliaze the Trasmmission and Reception Registers */

    Transmission = (GPIO_Config) /* GPIOA -PA2 ALTER FUN 7 USART2 TX*/
    {
        .Pin = hw_config->tx_pin,
        .Mode = GPIO_ALT_FN,
        .Output_Type = GPIO_PUSH_PULL,
        .Speed = FAST_SPEED,
        .Pull_Up_Down = GPIO_NO_PULL_UP_DOWN,
        .Alter = hw_config->af

    };

     Reception = (GPIO_Config) /* GPIOA -PA3 ALTER FUN 7 USART2 RX*/
    {
        .Pin = hw_config->rx_pin,
        .Mode = GPIO_ALT_FN,
        .Output_Type = GPIO_PUSH_PULL,
        .Speed = FAST_SPEED,
        .Pull_Up_Down = GPIO_PULL_UP,
        .Alter = hw_config->af

    };
    
    /* GPIOA initailze with alternate functions and other configs*/
    if(((gpio_init(hw_config->port,&Transmission)) != GPIO_OK) ||((gpio_init(hw_config->port,&Reception)) != GPIO_OK))
    {
        return UART_ERR_PARAM;
    }

    /*Enanble USART2 in APB1(45MHz) using 17th  bit*/

    *hw_config->rcc_en_reg |= (1<<hw_config->rcc_en_bit);
    (void) *hw_config->rcc_en_reg;

    /* Clear All the Control and Error Registers. Set BRR Registers with brr calculated above */
    hw_config->regs->CR1 =0u;
    hw_config->regs->CR2 =0u;
    hw_config->regs->CR3 =0u;
    hw_config->regs->BRR =brr;
    brr_used[id]=brr;
    errors[id] = (uart_errors){ 0,0,0,0};
    rb_init(&rx_rb[id]);

    /* Configure Control Reg1 with USART,Transimssion and Resception Enable*/
    hw_config->regs->CR1 = CR1_UE |CR1_TE |CR1_RE | CR1_RXNEIE;
    (void)nvic_set_priority((uint32_t)hw_config->irq, 6u);
    (void)nvic_enable((uint32_t)hw_config->irq);

    return UART_OK;


}


/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*
Function : uart_putc 
Pushes Data into DR Register once TXE bit is set ( indicates Tx can begin)

*/

uart_status uart_putc(uart_id id, uint8_t c)
{

    if((id>1))
    {
        return UART_ERR_PARAM;

    }
    uint32_t s = irq_save(); // stops all other interrupt temporrliy 
    int ok = rb_push(&tx_rb[id], c); //push the data into ring buffer
    hw[id].regs->CR1 |= CR1_TXNEIE;          /* TXEIE: make sure the handler is feeding */
    irq_restore(s); // Resume other interrupts

    return ok ? UART_OK : UART_ERR_TIMEOUT;;

}

/**********************************************************************************************************************/
/**********************************************************************************************************************/
/*
Function : uart_puts 
Pushes Characters into DR Register once TXE bit is set ( indicates Tx can begin)

*/

uart_status uart_puts(uart_id id, const char *s)
{

    uint32_t i;
    uart_status status;

    if((s == NULL) || (id>1))
    {
        return UART_ERR_PARAM;
    }
    
    
    for(i =0; s[i]!='\0';i++)
    {
       status = uart_putc(id,(uint8_t)s[i]);
       if( status != UART_OK)
       {
         return status;
       }

    }

    return UART_OK;

}


/**********************************************************************************************************************/
/**********************************************************************************************************************/
/*
Function : uart_write 
Pushes Characters into DR Register once TXE bit is set ( indicates Tx can begin)

*/

uart_status uart_write(uart_id id, const uint8_t *buf, uint32_t len)
{

    uint32_t i;
    uart_status status;

    if((buf == NULL) || (id>1))
    {
        return UART_ERR_PARAM;
    }
    
    
    for(i =0;i<len;i++)
    {
       status = uart_putc(id,buf[i]);
       if( status != UART_OK)
       {
         return status;
       }

    }

    return UART_OK;

}


/**********************************************************************************************************************/
/**********************************************************************************************************************/


/*
Function : uart_flush 
Checks if Transmission line is idel  ( TC is checked)

*/

uart_status uart_flush(uart_id id)
{

    
    if( (id>1))
    {
        return UART_ERR_PARAM;
    }

    if(wait_flag(hw[id].regs,SR_TC,100) != UART_OK)
    {
        return UART_ERR_TIMEOUT;
    }
    return UART_OK;

}

/**********************************************************************************************************************/
/**********************************************************************************************************************/


/*
Function : uart_getc 
Recevies the data and stores it. Errors also listed 

*/


uart_status uart_getc(uart_id id, uint8_t *out, uint32_t timeout_ms)
{
 
    uint32_t start;

    if (((unsigned)id > 1u) || (out == NULL)) {
        return UART_ERR_PARAM;
    }
    start = millis();
    while (!rb_pop(&rx_rb[id], out)) // Pop all data stored in Ring buffer after Reception
    {
        if ((timeout_ms != UART_WAIT_FOREVER) && ((millis() - start) >= timeout_ms)) 
        {
            return UART_ERR_TIMEOUT;
        }
    }
    return UART_OK;
}


/**********************************************************************************************************************/
/**********************************************************************************************************************/


/*
Function : uart_rx_ready 
Check for Rediness for Reception

*/

int uart_rx_ready(uart_id id)
{
    /* TODO: -1 for a bad id, otherwise 1 if SR_RXNE is set, else 0 */
    if( (id>1))
    {
        return UART_ERR_PARAM;
    }

    return ((hw[id].regs->SR & SR_RXNE) != 0u) ? 1 : 0;
    

}

/**********************************************************************************************************************/
/**********************************************************************************************************************/


/*
Function : uart_get_errors 
Store the Errors repoted while Reception

*/


void uart_get_errors(uart_id id, uart_errors *out)
{
    /* TODO: copy errors[id] to *out (check id and out first) */
    if((out == NULL) || (id>1))
    {
        return ;
    }

     *out = errors[id]; 
     

}


/**********************************************************************************************************************/
/**********************************************************************************************************************/


/*
Function : uart_actual_baud 
Calculate actual Baud rate

*/


uint32_t uart_actual_baud(uart_id id)
{
    uint32_t Buad_rate;
    if (((unsigned)id > 1u) || (brr_used[id] == 0u))
     {
        return 0u;                           /* bad id, or init not called yet */
     }
    Buad_rate = uart_actual_baud_from_brr(hw[id].pclk_hz, brr_used[id]);
    return Buad_rate;

             
}



/**********************************************************************************************************************/
/**********************************************************************************************************************/


static void uart_irq_common(uart_id id)
{
    USART_Reg *Reg = hw[id].regs;
    uint32_t Reg_SR = Reg->SR;

    if(Reg_SR & SR_RXNE ) // While Reception
    {
        uint8_t data = Reg->DR;

        if (Reg_SR & (SR_ORE | SR_FE | SR_NF | SR_PE)) // Check if any error present before loadingthe data
         {
            if (Reg_SR & SR_ORE) 
            { 
                errors[id].overrun++;
            }
            if (Reg_SR & SR_FE) 
            { 
                errors[id].framing++;
            }
            if (Reg_SR & SR_NF)
            { 
                errors[id].noise++;   
            }
            if (Reg_SR & SR_PE)  
            { 
                errors[id].parity++;  
            }
        } 

        if(!(rb_push(&rx_rb[id], data))) // push all the data to Rign buffer so it can be retrived in getc function
        {
            errors[id].overrun++;
        }


    }
    if(Reg->CR1 & (CR1_TXNEIE) && (Reg_SR & SR_TXE ) ) // While Transmission
    {
        uint8_t out;
         if(rb_pop(&tx_rb[id],&out)) // Pop all data stored in Ring buffer from Putc functions
         {
            Reg->DR = out; // move the data to DR for transmission
         }
         else
         {
            Reg->CR1 &= ~CR1_TXNEIE; // No Data present Turn off the T Interrupt enable
         }
    }
    
}

void USART1_IRQHandler(void) 
{ 
    uart_irq_common(UART_ID_1); 
}


void USART2_IRQHandler(void) 
{ 
    uart_irq_common(UART_ID_2); 
}