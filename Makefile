obj-m += gpio_chardev.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)
DEV := /dev/gpio_led

.PHONY: all clean load unload reload test chmod logs

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	$(RM) test_gpio

test_gpio: test_gpio.c
	$(CC) -Wall -Wextra -O2 -o $@ $<

load: all
	sudo insmod gpio_chardev.ko
	sudo chmod 666 $(DEV)

unload:
	-sudo rmmod gpio_chardev

reload: unload load

test: test_gpio
	sudo ./test_gpio

chmod:
	sudo chmod 666 $(DEV)

logs:
	dmesg | tail -40
