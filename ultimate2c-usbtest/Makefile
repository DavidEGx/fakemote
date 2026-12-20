EGC ?= ../build-2c/egc/embedded-game-controller
DRIVER := egc_feed.c $(EGC)/egc.c $(EGC)/usb_drivers/ultimate2c.c
FLAGS := -I$(EGC) -ffunction-sections -fdata-sections -Wl,--gc-sections
APP := apps/ultimate2c-usbtest
SDK := $(DEVKITPRO)/libogc
.PHONY: all test
all: $(APP)/boot.dol

$(EGC)/ultimate2c.h: ../patches/prepare-egc.sh ../patches/egc-ultimate2c.patch
	cd .. && sh patches/prepare-egc.sh

$(EGC)/usb_drivers/ultimate2c.c $(EGC)/egc.c: $(EGC)/ultimate2c.h


$(APP)/boot.dol: main.c probe.h transport.h guide.h Makefile $(DRIVER) $(EGC)/ultimate2c.h egc_feed.h
	$(DEVKITPPC)/bin/powerpc-eabi-gcc -std=gnu11 -Wall -Wextra -Werror -O2 -mrvl -mcpu=750 -meabi -mhard-float -I$(SDK)/include $(FLAGS) main.c $(DRIVER) -L$(SDK)/lib/wii -lfat -lwiiuse -lbte -logc -lm -o probe.elf
	$(DEVKITPRO)/tools/bin/elf2dol probe.elf $@

test: driver.out
	./driver.out
	$(CC) -I$(EGC) -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie test.c -o test.out
	./test.out
	$(CC) -I$(EGC) -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie hotplug.c -o hotplug.out
	./hotplug.out

driver.out: test_driver.c $(DRIVER) $(EGC)/ultimate2c.h egc_feed.h
	$(CC) -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie $(FLAGS) -DEGC_ULTIMATE2C_HID -Wno-unused-parameter -Wno-sign-compare test_driver.c $(DRIVER) $(EGC)/usb_drivers/sony*.c $(EGC)/usb_drivers/dragonrise.c -o $@
