EGC ?= ../build-2c/egc/embedded-game-controller
FLAGS := -I$(EGC) -ffunction-sections -fdata-sections -Wl,--gc-sections
APP := apps/ultimate2c-ledtest
SDK := $(DEVKITPRO)/libogc
.PHONY: all
all: $(APP)/boot.dol

$(EGC)/ultimate2c.h: ../patches/prepare-egc.sh ../patches/egc-ultimate2c.patch
	cd .. && sh patches/prepare-egc.sh

$(EGC)/usb_drivers/ultimate2c.c $(EGC)/egc.c: $(EGC)/ultimate2c.h

$(APP)/boot.dol: main.c ../ultimate2c-usbtest/probe.h ../ultimate2c-usbtest/transport.h Makefile $(EGC)/ultimate2c.h
	$(DEVKITPPC)/bin/powerpc-eabi-gcc -std=gnu11 -Wall -Wextra -Werror -O2 -mrvl -mcpu=750 -meabi -mhard-float -I$(SDK)/include $(FLAGS) main.c  -L$(SDK)/lib/wii -lfat -lwiiuse -lbte -logc -lm -o led.elf
	$(DEVKITPRO)/tools/bin/elf2dol led.elf $@
