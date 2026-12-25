#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "gpio.h"
#include "clock.h"
#include "NVIC.h"


#define RCC_APB2ENR       REG(0x40023844u)
#define SYSCFG_EXTICR(i)  REG(0x40013808u + 4u * (i))   /* i = 0..3 = EXTICR1..4 */
#define EXTI_IMR          REG(0x40013C00u)
#define EXTI_RTSR         REG(0x40013C08u)
#define EXTI_FTSR         REG(0x40013C0Cu)
#define EXTI_PR           REG(0x40013C14u)

static gpio_callback_t callbacks[16];     /* one slot per pin number */
static GPIO_Reg       *line_owner[16];    /* which port owns each EXTI line */

/* NVIC IRQ number for an EXTI line, or -1 if the line is invalid */
static int exti_irq_for_line(uint8_t line)
{
    if (line <= 4u)  { return 6 + (int)line; }   /* EXTI0..EXTI4 = IRQ 6..10 */
    if (line <= 9u)  { return 23; }              /* EXTI9_5 */
    if (line <= 15u) { return 40; }              /* EXTI15_10 */
    return -1;
}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*
 "Port_index" function used to get the port index
 GPIOA : 0
 GPIOB : 1
 GPIOC : 2 .....
 Return the Index value
*/
uint8_t Port_index (GPIO_Reg *port)
{
    uint8_t port_val = 0;
    port_val = (((uint32_t) port - (uint32_t)GPIOA)/ 0x400u);
    return port_val;
}
/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*
"gpio_init" function used for Initailizing the Register
GPIOx_----
Return: OK /ERROR
*/

gpio_status gpio_init(GPIO_Reg *port, const GPIO_Config *cfg)
{
uint32_t pin;
    uint32_t sh;

    /* Check the pointers first, then the values */
    if ((port == NULL) || (cfg == NULL)) {
        return GPIO_ERR_PARAM;
    }
    if ((cfg->Pin > 15u) || (cfg->Alter > 15u) ||
        ((unsigned)cfg->Mode > (unsigned)GPIO_ANALOG) ||
        ((unsigned)cfg->Output_Type > (unsigned)GPIO_OPEN_DRAIN) ||
        ((unsigned)cfg->Speed > (unsigned)HIGH_SPEED) ||
        ((unsigned)cfg->Pull_Up_Down > (unsigned)GPIO_PULL_DOWN)) {   /* 3 is reserved */
        return GPIO_ERR_PARAM;
    }

    pin = cfg->Pin;

    /* Port clock, then a read-back so it has time to start */
    RCC_AHB1ENR |= (1u << Port_index(port));
    (void)RCC_AHB1ENR;

    /* 1 bit per pin */
    port->OTYPER  = (port->OTYPER  & ~(1u << pin))
                  | ((uint32_t)cfg->Output_Type << pin);

    /* 2 bits per pin: the shift is 2 * pin, the mask is 3 shifted by the SAME amount */
    port->OSPEEDR = (port->OSPEEDR & ~(3u << (2u * pin)))
                  | ((uint32_t)cfg->Speed << (2u * pin));

    port->PUPDR   = (port->PUPDR   & ~(3u << (2u * pin)))
                  | ((uint32_t)cfg->Pull_Up_Down << (2u * pin));

    /* 4 bits per pin: AFRL for pins 0..7, AFRH for pins 8..15 */
    if (cfg->Mode == GPIO_ALT_FN) {
        if (pin <= 7u) {
            sh = 4u * pin;
            port->AFRL = (port->AFRL & ~(0xFu << sh)) | ((uint32_t)cfg->Alter << sh);
        } else {
            sh = 4u * (pin - 8u);
            port->AFRH = (port->AFRH & ~(0xFu << sh)) | ((uint32_t)cfg->Alter << sh);
        }
    }

    /* Mode last, so the pin never connects to the wrong thing while it's half set up */
    port->MODER   = (port->MODER   & ~(3u << (2u * pin)))
                  | ((uint32_t)cfg->Mode << (2u * pin));

    return GPIO_OK;
}
/**********************************************************************************************************************/
/**********************************************************************************************************************/
/*
"gpio_write" function to write/set the output
return : None
*/

void gpio_write(GPIO_Reg *port, uint8_t pin, uint8_t level)
{
    /*Check if pin is limit and port is not NULL*/
    if ((pin >15) || (port == NULL))
    {
        return;

    }

    /* set the BSRR Register separate bit for setting and resetting
       set(1) : BSSR [15:0]
       reset(0): BSRR [16-31]
    */

    if( level ==1)
    {
        port->BSRR = (1 << pin); /*Set the register*/
    }
    else
    {
        port->BSRR = (1 << (pin + 16)); /* Reset the Register*/
    }

}


/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*
"gpio_toggle" function to toggle the output
return : None
*/


void gpio_toggle(GPIO_Reg *port, uint8_t pin)
{
     /*Check if pin is limit and port is not NULL*/
    if ((pin >15) || (port == NULL))
    {
        return;

    }

    /* ODR Register is to toggle since the bit can be set and reset at same place*/
    port->ODR ^= (1 << pin);


}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*

"gpio_irq_config" : Configuartion of Interrupt
port-> Interuupt port (GPIOA, GPIOB...)
pin -> Interrupt pin (PA1,PA5,PC13....)
edge -> Interrupt to trigger in which edge 
cb -> Callback function when interrupt is triggered
*/
gpio_status gpio_irq_config(GPIO_Reg *port, uint8_t pin, GPIO_Edge edge, gpio_callback_t cb)
{
    uint32_t port_idx;
    uint32_t shift;
    int      irq;

    /* 1. Validate the below   */
    if ((port == 0) || (cb == 0) || (pin > 15u))
    {
        return GPIO_ERR_PARAM;
    }
    if ((edge != GPIO_EDGE_FALLING) && (edge != GPIO_EDGE_RISING) && (edge != GPIO_EDGE_BOTH)) // Check for Edge
    {
        return GPIO_ERR_PARAM;
    }

    /* 2. One port per EXTI line 
        check if there is any previous Interrupt trigger with same PIN and GPIOX
    */
    if ((line_owner[pin] != 0) && (line_owner[pin] != port)) 
    {
        return GPIO_ERR_BUSY;
    }
     /* Using PIN get the position of EXTI ( [3:0] -> [17:13], 9_5 -> 30 , 15_10 ->40) */
    irq      = exti_irq_for_line(pin);
    port_idx = ((uint32_t)port - 0x40020000u) / 0x400u;   /* A=0, B=1, C=2 ... */

    /* 3. Mask the line while we change it */
    EXTI_IMR &= ~(1u << pin);

    /* 4. SYSCFG clock, then route the port to the EXTI line */
    RCC_APB2ENR |= (1u << 14);
    (void)RCC_APB2ENR;

    /* Update the SYSCFG_EXTICRx and select the pin by selecting SYSCFG_EXTICRx and port by port_idx */
    shift = 4u * (pin & 3u);
    SYSCFG_EXTICR(pin >> 2) = (SYSCFG_EXTICR(pin >> 2) & ~(0xFu << shift))
                            | (port_idx << shift);

    /* 5. Edge selection */
    if ((edge == GPIO_EDGE_RISING) || (edge == GPIO_EDGE_BOTH)) 
    {
        EXTI_RTSR |= (1u << pin);
    } else 
    {
        EXTI_RTSR &= ~(1u << pin);
    }

    if ((edge == GPIO_EDGE_FALLING) || (edge == GPIO_EDGE_BOTH)) 
    {
        EXTI_FTSR |= (1u << pin);
    } else 
    {
        EXTI_FTSR &= ~(1u << pin);
    }

    /* 6. Clear any stale pending flag (write 1 to clear, so plain =) */
    EXTI_PR = (1u << pin);

    /* 7. Register the callback function and Line owner port*/
    callbacks[pin]  = cb;
    line_owner[pin] = port;

    /* 8. Unmask the line */
    EXTI_IMR |= (1u << pin);

    /* 9. NVIC: priority first, then enable */
    if (nvic_set_priority((uint32_t)irq, 5u) != NVIC_OK) 
    {
        return GPIO_ERR_PARAM;
    }
    if (nvic_enable((uint32_t)irq) != NVIC_OK) 
    {
        return GPIO_ERR_PARAM;
    }

    return GPIO_OK;
}


static void exti_dispatch(uint8_t first, uint8_t last)
{
    uint32_t pending = EXTI_PR;

    for (uint8_t line = first; line <= last; line++) 
    {
        if (pending & (1u << line)) 
        {
            EXTI_PR = (1u << line);          /* clear first (write 1) */
            if (callbacks[line]) 
            {
                callbacks[line]();           /* calls on_button() */
            }
        }
    }
}

void EXTI15_10_IRQHandler(void)
{
     exti_dispatch(10, 15); 

}

void gpio_irq_disable(GPIO_Reg *port, uint8_t pin)
{
    if ((port == 0) || (pin > 15u) || (line_owner[pin] != port)) {
        return;
    }

    EXTI_IMR &= ~(1u << pin);        /* mask the line */
    EXTI_PR   = (1u << pin);         /* clear pending (write 1) */
    callbacks[pin]  = 0;
    line_owner[pin] = 0;             /* release the line */
}
