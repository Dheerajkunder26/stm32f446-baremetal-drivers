.RECIPEPREFIX = >

CC      = arm-none-eabi-gcc
SIZE    = arm-none-eabi-size
LDFLAGS = -T linker.ld -Wl,-Map=out.map -Wl,--gc-sections -Wl,--no-warn-rwx-segments
CFLAGS = -mcpu=cortex-m4 -mthumb -O0 -g -Wall -Wextra -ffreestanding -nostdlib -Isrc
SRC    = src/startup.c src/main.c src/clock.c

out.elf: $(SRC) linker.ld
> $(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $@
> $(SIZE) $@

flash: out.elf
> openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program out.elf verify reset exit"

clean:
> rm -f out.elf out.map

.PHONY: flash clean