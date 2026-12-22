#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "NVIC.h"

/**********************************************************************************************************************/
/**********************************************************************************************************************/

nvic_status nvic_enable(uint32_t irq)
{

    if ( irq > NVIC_MAX_IRQ)
    {
        return NVIC_ERR_PARAM;
    }

    NVIC_ISER(irq >> 5) = 1u << (irq & 31u);
    
    return NVIC_OK;
}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

nvic_status nvic_disable(uint32_t irq)
{
    if ( irq > NVIC_MAX_IRQ)
    {
        return NVIC_ERR_PARAM;
    }

    NVIC_ICER(irq >> 5) = (1u << (irq & 31u));

    return NVIC_OK;


}

/**********************************************************************************************************************/
/**********************************************************************************************************************/


nvic_status nvic_set_priority(uint32_t irq, uint8_t prio)
{
    if ( (irq > NVIC_MAX_IRQ) || (prio > NVIC_PRIO_MAX))
    {
        return NVIC_ERR_PARAM;
    }

    NVIC_IPR(irq) = (uint8_t)(prio << 4);  

    return NVIC_OK;

}

/**********************************************************************************************************************/
/**********************************************************************************************************************/


int nvic_get_priority(uint32_t irq)
{
    uint8_t priority ;

    if ( irq > NVIC_MAX_IRQ)
    {
        return NVIC_ERR_PARAM;
    }

    priority =  (NVIC_IPR(irq) >> 4);
    return priority;


}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

nvic_status nvic_set_pending(uint32_t irq)
{

    if ( irq > NVIC_MAX_IRQ)
    {
        return NVIC_ERR_PARAM;
    }

    NVIC_ISPR(irq >> 5) = (1u << (irq & 31u));
    
    return NVIC_OK;

}

/**********************************************************************************************************************/
/**********************************************************************************************************************/



nvic_status nvic_clear_pending(uint32_t irq)
{
      if ( irq > NVIC_MAX_IRQ)
    {
        return NVIC_ERR_PARAM;
    }

    NVIC_ICPR(irq >> 5) = (1u << (irq & 31u));

    return NVIC_OK;

}

/**********************************************************************************************************************/
/**********************************************************************************************************************/


nvic_status nvic_set_system_priority(sys_exc exc, uint8_t prio)
{

    if ((prio > NVIC_PRIO_MAX))
    {
        return NVIC_ERR_PARAM;
    }

    switch (exc)
    {
    case EXC_MEMMANAGE:
    case EXC_BUSFAULT:
    case EXC_USAGEFAULT:
    case EXC_SVCALL:
    case EXC_DEBUGMON:
    case EXC_PENDSV:
    case EXC_SYSTICK:
        break;
    default:
        return NVIC_ERR_PARAM;
    }

    SCB_SHPR(exc) = (uint8_t)(prio << 4);
    
    return NVIC_OK;

}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

int nvic_is_enabled(uint32_t irq)
{
    if (irq > NVIC_MAX_IRQ) 
    {
        return NVIC_ERR_PARAM;
    }
    return (int)((NVIC_ISER(irq >> 5) >> (irq & 31u)) & 1u);
}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

int nvic_is_pending(uint32_t irq)
{
    if (irq > NVIC_MAX_IRQ) 
    {
        return NVIC_ERR_PARAM;
    }
    return (int)((NVIC_ISPR(irq >> 5) >> (irq & 31u)) & 1u);
}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

int nvic_is_active(uint32_t irq)
{
    if (irq > NVIC_MAX_IRQ) 
    {
        return NVIC_ERR_PARAM;
    }
    return (int)((NVIC_IABR(irq >> 5) >> (irq & 31u)) & 1u);
}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*
"irq_save" Function used to turn off Interuppt keeping the values in NVIC.
Note: Use only if required ( Switch = 1: interrupts are blocked (they wait, they aren't lost).
Switch = 0: interrupts work normally.)

*/
uint32_t irq_save(void)
{
    uint32_t primask;
    __asm volatile ("mrs %0, primask" : "=r"(primask) : : "memory");
    __asm volatile ("cpsid i" : : : "memory");
    return primask;
}

/**********************************************************************************************************************/
/**********************************************************************************************************************/

/*
"irq_restore" function used to restore the Interrupt
Note: This should be called after calling Irq_save to continue the operations.Keep the code between them to a few lines.
*/
void irq_restore(uint32_t state)
{
    __asm volatile ("msr primask, %0" : : "r"(state) : "memory");
}