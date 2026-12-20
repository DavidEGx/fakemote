SDK := $(DEVKITPRO)/libogc
apps/fm-slot-check/boot.dol: main.c builds.h Makefile
	$(DEVKITPPC)/bin/powerpc-eabi-gcc -std=gnu11 -Wall -Wextra -Werror -O2 -mrvl -mcpu=750 -meabi -mhard-float -I$(SDK)/include main.c -L$(SDK)/lib/wii -lfat -lwiiuse -lbte -logc -lm -o check.elf
	$(DEVKITPRO)/tools/bin/elf2dol check.elf $@
