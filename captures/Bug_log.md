
 -- Bug 1:
 symptom: Uart is not enabled
 Root Cause : Used wrogn regsiter to update the Alternate function for GPIOA PA2 and PA3
 How found : Register Dump wher the ALTERNATE FUN Reg was 0x000000 Whcih sould have been 0x000007700





 -- Bug 2:
 symptom: lag until typing in UART
 Root Cause : Wrong flag check ( used RX instead of TX in Reception part)
 How found : Code Review , not error in regsiter dump but check flag

 

 -- Bug 3:
 symptom: No output in picocom terminal
 Root Cause : Wrong IRQ set and DMA_HIFCR used |= instaed of = 
 How found : Code Review , not error in regsiter dump but check flag