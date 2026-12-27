#include <stdint.h>
#include <stdlib.h>

/* Symbols defined in linker.ld */
extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;

int  main(void);
void Reset_Handler(void);
void Default_Handler(void);

/* Every exception handler defaults to Default_Handler unless you define your own */
void NMI_Handler(void)         __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)         __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)      __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void EXTI0_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void EXTI1_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void EXTI2_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void EXTI3_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA1_Stream6_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void EXTI9_4_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void USART1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void USART2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void EXTI15_10_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));


#define IRQ_BASE 16

/* Designated initializers put each entry at its exact index; the rest stay 0.
   Only enable an IRQ in the NVIC if its slot is filled in here. */
__attribute__((section(".isr_vector"), used))
const uint32_t vector_table[IRQ_BASE + 41] = {
    [0]  = (uint32_t)&_estack,
    [1]  = (uint32_t)Reset_Handler,
    [2]  = (uint32_t)NMI_Handler,
    [3]  = (uint32_t)HardFault_Handler,
    [4]  = (uint32_t)MemManage_Handler,
    [5]  = (uint32_t)BusFault_Handler,
    [6]  = (uint32_t)UsageFault_Handler,
    [11] = (uint32_t)SVC_Handler,
    [12] = (uint32_t)DebugMon_Handler,
    [14] = (uint32_t)PendSV_Handler,
    [15] = (uint32_t)SysTick_Handler,
    [IRQ_BASE + 6] = (uint32_t)EXTI0_IRQHandler,
    [IRQ_BASE + 7] = (uint32_t)EXTI1_IRQHandler,
    [IRQ_BASE + 8] = (uint32_t)EXTI2_IRQHandler,
    [IRQ_BASE + 9] = (uint32_t)EXTI3_IRQHandler,
    [IRQ_BASE + 17] = (uint32_t)DMA1_Stream6_IRQHandler,
    [IRQ_BASE + 23] = (uint32_t)EXTI9_4_IRQHandler,
    [IRQ_BASE + 37] = (uint32_t)USART1_IRQHandler,
    [IRQ_BASE + 38] = (uint32_t)USART2_IRQHandler,
    [IRQ_BASE + 40] = (uint32_t)EXTI15_10_IRQHandler,   /* IRQ 40, offset 0xE0 */
};

void Reset_Handler(void)
{
    /* 1. Copy initialized data from flash (LMA) to RAM (VMA) */
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* 2. Zero the .bss section */
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0;
    }

    /* 3. Run the program */
    main();

    /* main should never return; if it does, stop here */
    while (1) { }
}

void Default_Handler(void)
{
    while (1) { }
}