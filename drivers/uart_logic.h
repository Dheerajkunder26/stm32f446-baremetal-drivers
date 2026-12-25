#ifndef UART_LOGIC_H
#define UART_LOGIC_H

#include <stdint.h>
#include <stdlib.h>



#define UART_BRR_MIN  16u        /* mantissa of 0 is invalid */
#define UART_BRR_MAX  0xFFFFu

/* BRR = PCLK / baud, rounded to the nearest integer (OVER8 = 0) */
static inline uint32_t uart_calc_brr(uint32_t pclk, uint32_t baud)
{
    return (pclk + (baud / 2u)) / baud;
}


/* Real baud rate produced by a given BRR */
static inline uint32_t uart_actual_baud_from_brr(uint32_t pclk, uint32_t brr)
{
    return pclk / brr;
}


/* Signed error in parts per million (10000 ppm = 1 percent) */
static inline int32_t uart_error_ppm(uint32_t actual, uint32_t target)
{
    return (int32_t)(((int64_t)actual - (int64_t)target) * 1000000 / (int64_t)target);
}

/* 1 if the BRR is within what the register can hold */
static inline int uart_brr_valid(uint32_t brr)
{
    return (brr >= UART_BRR_MIN) && (brr <= UART_BRR_MAX);
}

#endif