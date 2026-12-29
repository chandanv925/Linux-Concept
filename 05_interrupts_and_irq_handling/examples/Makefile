ifneq ($(KERNELRELEASE),)
obj-m += irq_demo.o
obj-m += arm_temp_irq_driver.o
obj-m += arm_temp_threaded_irq_driver.o
else
KDIR ?= /lib/modules/$(shell uname -r)/build

CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic

.PHONY: all modules clean

all: signal_interrupt

signal_interrupt: signal_interrupt.c
	$(CC) $(CFLAGS) -o $@ $<

modules:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	rm -f signal_interrupt
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
endif
