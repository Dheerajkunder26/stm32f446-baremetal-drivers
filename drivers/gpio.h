#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>
#define REG(a) (*(volatile uint32_t *)(a))

typedef struct GPIO_Reg_type_t
{
    volatile uint32_t MODER;
    volatile uint32_t OTYPER;
    volatile uint32_t OSPEEDR;
    volatile uint32_t PUPDR;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFRL;
    volatile uint32_t AFRH;

} GPIO_Reg;


#define GPIOA ((GPIO_Reg *)0x40020000u)
#define GPIOB ((GPIO_Reg *)0x40020400u)
#define GPIOC ((GPIO_Reg *)0x40020800u)
#define RCC_AHB1ENR   REG(0x40023830u)
#define SHPR3_SYSTICK (*(volatile uint8_t *)0xE000ED23u) 


typedef enum GPIO_Mode_t
{
    GPIO_INPUT = 0 ,
    GPIO_OUTPUT,
    GPIO_ALT_FN,
    GPIO_ANALOG
} GPIO_Mode;

typedef enum GPIO_Output_Type_t
{
    GPIO_PUSH_PULL = 0 ,
    GPIO_OPEN_DRAIN
} GPIO_Output_Type;

typedef enum GPIO_Speed_t
{
    LOW_SPEED =0 ,
    MEDIUM_SPEED,
    FAST_SPEED,
    HIGH_SPEED
} GPIO_Speed;

typedef enum GPIO_Pull_Up_Down_t
{
    GPIO_NO_PULL_UP_DOWN = 0 ,
    GPIO_PULL_UP,
    GPIO_PULL_DOWN
} GPIO_Pull_Up_Down;

typedef enum GPIO_Edge_t
{
    GPIO_EDGE_RISING = 0 ,
    GPIO_EDGE_FALLING,
    GPIO_EDGE_BOTH
} GPIO_Edge;

typedef struct GPIO_Config_t
{
    uint8_t Pin; //0-15
    GPIO_Mode Mode;
    GPIO_Output_Type Output_Type;
    GPIO_Speed Speed;
    GPIO_Pull_Up_Down Pull_Up_Down;
    uint8_t Alter; // 0 -15 Alternative function selection

} GPIO_Config;

typedef enum gpio_status_t
{ 
    GPIO_OK = 0, 
    GPIO_ERR_BUSY =1,
    GPIO_ERR_PARAM = -1 
} gpio_status;




typedef void (*gpio_callback_t)(void);


gpio_status gpio_init(GPIO_Reg *port, const GPIO_Config *cfg);

void          gpio_write(GPIO_Reg *port, uint8_t pin, uint8_t level);

uint8_t       gpio_read(GPIO_Reg *port, uint8_t pin);

void          gpio_toggle(GPIO_Reg *port, uint8_t pin);

gpio_status gpio_irq_config(GPIO_Reg *port, uint8_t pin, GPIO_Edge edge, gpio_callback_t cb);

void gpio_irq_disable(GPIO_Reg *port, uint8_t pin);

#endif
