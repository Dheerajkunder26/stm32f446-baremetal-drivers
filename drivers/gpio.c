#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "gpio.h"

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

    /* Check if the pin number and alternate functionis in limit {0-15}, and Port is not NULL */
    if ((cfg->Pin >15) || (port == NULL )|| (cfg == NULL) || (cfg->Alter >15) )
    {
        return GPIO_ERR_PARAM; /* Return Error Value*/
    }

    /* Initailze clock for the respective port */ 
    RCC_AHB1ENR |= (1U << (Port_index(port)));
    

    /* Clear the respective bits and load the value by shifting bits & multiplication is done for the array [x:y]*/
    port->OTYPER =  ((port->OTYPER  & ~(1u<< cfg->Pin))        | (cfg->Output_Type << cfg->Pin)); 
    port->OSPEEDR = ((port->OSPEEDR & ~((3u<< cfg->Pin) * 2))  | (cfg->Speed << ((cfg->Pin) * 2)));
    port->PUPDR =   ((port->PUPDR   & ~((3u<< cfg->Pin) * 2))  | (cfg->Pull_Up_Down << ((cfg->Pin) * 2)));

    /* Initalize Alternate functions for A-H Registers 
       AFRL  : A-H 0-7 alter function (AF0..AF7 : -> AFO will conatin many aternate function ( 0000 -> 1111) so four bits multiplication)
       AFRH : A-H 8-15 alter function  (AF8..AF15 : -> AF8 will conatin many aternate function ( 0000 -> 1111) so four bits multiplication)
    */
    if(port->MODER == GPIO_ALT_FN )
    {
        if (cfg->Alter <= 7u)
        {
            port->AFRL = (port->AFRL & ~((3u<< cfg->Pin) *4)) | (cfg->Alter <<((cfg->Pin)*4));
        }
        else
        {
            port->AFRH = (port->AFRH & ~((3u<< cfg->Pin) *4)) | (cfg->Alter <<((cfg->Pin)*4));

        }
    }
    
    /* MODE selction is done at the end by clearing ti first and then setting it*/
    port->MODER =   ((port->MODER   & ~((3u<< cfg->Pin) * 2))  | (cfg->Mode << ((cfg->Pin) * 2)));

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