ifneq ($(KERNELRELEASE),)
obj-m += 01_kernel_address_types.o
obj-m += 02_arm64_mmu_sysregs.o
obj-m += 08_kmalloc_cache.o
obj-m += 09_allocation_api_compare.o
obj-m += 10_dma_mapping_demo.o
obj-m += 06_buddy_demo.o
else
KDIR ?= /lib/modules/$(shell uname -r)/build

CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic

.PHONY: all modules clean

all: 06_buddy_observe 07_zone_numa_info 08_slabinfo

06_buddy_observe: 06_buddy_observe.c
	$(CC) $(CFLAGS) -o $@ $<

07_zone_numa_info: 07_zone_numa_info.c
	$(CC) $(CFLAGS) -o $@ $<

08_slabinfo: 08_slabinfo.c
	$(CC) $(CFLAGS) -o $@ $<

modules:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	rm -f 06_buddy_observe 07_zone_numa_info 08_slabinfo
	if [ -f "$(KDIR)/Makefile" ]; then \
		$(MAKE) -C $(KDIR) M=$(CURDIR) clean; \
	fi
endif
