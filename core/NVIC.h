#ifndef NVIC_H
#define NVIC_H

#include <stdint.h>


#define REG(a) (*(volatile uint32_t *)(a))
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



static void nvic_enable(uint32_t irq);
static void nvic_set_priority(uint32_t irq, uint8_t prio) ;

#endif