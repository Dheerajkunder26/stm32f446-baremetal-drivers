.RECIPEPREFIX = >

CC      = arm-none-eabi-gcc
SIZE    = arm-none-eabi-size
BUILD   = build
INCS    = -Icore -Idrivers
CFLAGS  = -mcpu=cortex-m4 -mthumb -O0 -g -Wall -Wextra -ffreestanding -nostdlib $(INCS) $(EXTRA)
LDFLAGS = -T linker/stm32f446re.ld -Wl,-Map=$(BUILD)/out.map -Wl,--gc-sections -Wl,--no-warn-rwx-segments
SRC     = startup/startup.c app/main.c drivers/gpio.c $(wildcard core/*.c) $(wildcard drivers/*.c)

$(BUILD)/out.elf: $(SRC) $(wildcard core/*.h drivers/*.h) linker/stm32f446re.ld
> mkdir -p $(BUILD)
> $(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $@
> $(SIZE) $@

flash: $(BUILD)/out.elf
> openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program $(BUILD)/out.elf verify reset exit"

clean:
> rm -rf $(BUILD)

.PHONY: flash clean