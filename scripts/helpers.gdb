set pagination off

# ---- UART (USART2) ----
define uart2
  set $sr  = *(unsigned int *)0x40004400
  set $brr = *(unsigned int *)0x40004408
  set $cr1 = *(unsigned int *)0x4000440C
  printf "USART2_SR  = 0x%08x  TXE=%d TC=%d RXNE=%d ORE=%d NF=%d FE=%d PE=%d\n", $sr, ($sr>>7)&1, ($sr>>6)&1, ($sr>>5)&1, ($sr>>3)&1, ($sr>>2)&1, ($sr>>1)&1, $sr&1
  printf "USART2_BRR = 0x%08x  mantissa=%d fraction=%d\n", $brr, $brr>>4, $brr&15
  printf "USART2_CR1 = 0x%08x  UE=%d TE=%d RE=%d\n", $cr1, ($cr1>>13)&1, ($cr1>>3)&1, ($cr1>>2)&1
  printf "RCC_APB1ENR bit17 (USART2EN) = %d\n", (*(unsigned int *)0x40023840 >> 17) & 1
  printf "GPIOA_AFRL = 0x%08x  (expect 0x7700 for PA2/PA3)\n", *(unsigned int *)0x40020020
end
document uart2
Decode USART2 registers. Does not touch DR.
end

# ---- Clock ----
define clk
  set $cr   = *(unsigned int *)0x40023800
  set $pll  = *(unsigned int *)0x40023804
  set $cfgr = *(unsigned int *)0x40023808
  set $acr  = *(unsigned int *)0x40023C00
  printf "RCC_CR      = 0x%08x  HSERDY=%d PLLRDY=%d\n", $cr, ($cr>>17)&1, ($cr>>25)&1
  printf "RCC_PLLCFGR = 0x%08x  M=%d N=%d P=%d  (expect 0x27402D04: 4, 180, 2)\n", $pll, $pll&0x3f, ($pll>>6)&0x1ff, ((($pll>>16)&3)+1)*2
  printf "RCC_CFGR    = 0x%08x  SWS=%d (2 = PLL)  HPRE=%d PPRE1=%d PPRE2=%d\n", $cfgr, ($cfgr>>2)&3, ($cfgr>>4)&15, ($cfgr>>10)&7, ($cfgr>>13)&7
  printf "FLASH_ACR   = 0x%08x  latency=%d (expect 0x705, 5)\n", $acr, $acr&15
end

# ---- NVIC and EXTI for the button (IRQ 40, line 13) ----
define irq40
  printf "NVIC_ISER1 = 0x%08x  (bit 8 = IRQ40 enabled: %d)\n", *(unsigned int *)0xE000E104, (*(unsigned int *)0xE000E104 >> 8) & 1
  printf "IRQ40 priority byte = 0x%02x  (expect 0x50)\n", *(unsigned char *)0xE000E428
  printf "SysTick priority    = 0x%02x  (expect 0x10)\n", *(unsigned char *)0xE000ED23
  printf "SYSCFG_EXTICR4 = 0x%08x  (expect 0x20 for PC13)\n", *(unsigned int *)0x40013814
  printf "EXTI_IMR = 0x%08x  FTSR = 0x%08x  PR = 0x%08x\n", *(unsigned int *)0x40013C00, *(unsigned int *)0x40013C0C, *(unsigned int *)0x40013C14
end

# ---- Quick view of the program's own variables ----
define status
  printf "clk_status=%d  uart_init_status=%d  btn_status=%d  press_count=%u\n", clk_status, uart_init_status, btn_status, press_count
  printf "ms_ticks=%u\n", 'systick.c'::ms_ticks
  info registers pc sp
end
