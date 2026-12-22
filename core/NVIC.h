#ifndef NVIC_H
#define NVIC_H

#include <stdint.h>
#include "gpio.h"


#define NVIC_ISER(n)  REG(0xE000E100u + 4u * (n))
#define NVIC_ICER(n)  REG(0xE000E180u + 4u * (n))
#define NVIC_ISPR(n)  REG(0xE000E200u + 4u * (n))
#define NVIC_ICPR(n)  REG(0xE000E280u + 4u * (n))
#define NVIC_IABR(n)  REG(0xE000E300u + 4u * (n))
#define NVIC_IPR(irq) (*(volatile uint8_t *)(0xE000E400u + (irq)))
#define SCB_SHPR(e)   (*(volatile uint8_t *)(0xE000ED18u + ((e) - 4u)))


#define NVIC_MAX_IRQ    96u    
#define NVIC_PRIO_MAX   15u    

/**********************************************************************************************************************/
/**********************************************************************************************************************/

typedef enum nvic_status_t
{
    NVIC_OK         =  0,
    NVIC_ERR_PARAM  = -1
} nvic_status;


typedef enum irq_num 
{
    IRQ_EXTI0       = 6,
    IRQ_EXTI1       = 7,
    IRQ_EXTI2       = 8,
    IRQ_EXTI3       = 9,
    IRQ_EXTI4       = 10,
    IRQ_DMA1_S5     = 16,
    IRQ_DMA1_S6     = 17,
    IRQ_TIM2        = 28,
    IRQ_I2C1_EV     = 31,
    IRQ_I2C1_ER     = 32,
    IRQ_SPI1        = 35,
    IRQ_USART1      = 37,
    IRQ_USART2      = 38,
    IRQ_EXTI9_5     = 23,
    IRQ_EXTI15_10   = 40
} irq_num_t;


typedef enum sys_exc_t
{
    EXC_MEMMANAGE = 4,
    EXC_BUSFAULT  = 5,
    EXC_USAGEFAULT = 6,
    EXC_SVCALL    = 11,
    EXC_DEBUGMON  = 12,
    EXC_PENDSV    = 14,
    EXC_SYSTICK   = 15
} sys_exc;


/**********************************************************************************************************************/
/**********************************************************************************************************************/

/**** Functions ****/

nvic_status nvic_enable(uint32_t irq);

nvic_status nvic_disable(uint32_t irq);

nvic_status nvic_set_priority(uint32_t irq, uint8_t prio);

int nvic_get_priority(uint32_t irq);          

nvic_status nvic_set_pending(uint32_t irq);

nvic_status nvic_clear_pending(uint32_t irq);

int nvic_is_enabled(uint32_t irq);

int nvic_is_pending(uint32_t irq);

int nvic_is_active(uint32_t irq);

nvic_status nvic_set_system_priority(sys_exc exc, uint8_t prio);

uint32_t irq_save(void);

void irq_restore(uint32_t state);


/**********************************************************************************************************************/
/**********************************************************************************************************************/

#endif