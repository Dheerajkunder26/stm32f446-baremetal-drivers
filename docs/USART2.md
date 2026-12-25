USART2
  Base address:        0x4000 4400
  Bus and clock:       APB1 , 45 MHz
  RCC enable:          RCC_APB1ENR, bit 17
  GPIO:                GPIOA
  Pins and AF:         TX PA2 , RX PA3 , AF7
  IRQ number:          38

Registers (offset, reset value)
  SR   : 0x00 , 0x0000 00C0
  DR   : 0x04 , undefined (check the manual)
  BRR  : 0x08 , 0x0000 0000
  CR1  : 0x0C , 0x0000 0000

SR flags                      Cleared by
  TXE  (bit 7)               write to DR
  TC   (bit 6)               read SR, then write DR
  RXNE (bit 5)               read DR
  IDLE (bit 4)               read SR, then read DR
  ORE  (bit 3)               read SR, then read DR
  NF   (bit 2)               read SR, then read DR
  FE   (bit 1)               read SR, then read DR
  PE   (bit 0)               read SR, then read DR

CR1 bits used: UE bit 13 , TE bit 3 , RE bit 2
BRR formula (OVER8 = 0): BRR = PCLK / baud
                         (mantissa in bits 15:4, fraction in bits 3:0)
Sending procedure:   1. wait until TXE = 1
                     2. write the byte to DR
                     (to be sure the frame is fully out, wait for TC = 1)
Receiving procedure: 1. wait until RXNE = 1
                     2. read SR (capture the error flags)
                     3. read DR (gets the byte and clears RXNE)