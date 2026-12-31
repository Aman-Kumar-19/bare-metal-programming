# make DFP=<SG61 DFP include dir> CMSIS=<CMSIS/Core/Include>
CC      := arm-none-eabi-gcc
CFLAGS  := -mcpu=cortex-m4 -mthumb -Os -g -Wall -Wextra -Werror \
           -ffunction-sections -fdata-sections -D__PIC32CX1025SG61128__ \
           -Ibuild_support/compat $(addprefix -I,$(wildcard drivers/*)) \
           -isystem $(DFP) -isystem $(CMSIS)
LDFLAGS := -T build_support/linker.ld -nostartfiles -Wl,--gc-sections \
           --specs=nano.specs --specs=nosys.specs

EXAMPLES := $(notdir $(wildcard examples/*))
COMMON   := $(wildcard drivers/*/*.c) build_support/startup.c

all: $(EXAMPLES:%=out/%.elf)

out/%.elf: examples/%/main.c $(COMMON) build_support/linker.ld
	@mkdir -p out
	$(CC) $(CFLAGS) $< $(COMMON) $(LDFLAGS) -o $@

clean:
	rm -rf out

.PHONY: all clean
