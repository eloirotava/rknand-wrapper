# rknandw: wrapper do driver de NAND da Rockchip (RK322x) para kernel atual.
#
#   make KDIR=/arvore/do/kernel ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf-
#
# vendor/ e o drivers/rk_nand do Rockchip 6.1, intocado (ORIGEM-vendor.txt).
# Toda adaptacao fica em compat/ (e em patches/, se um dia precisar).
KDIR ?= /lib/modules/$(shell uname -r)/build
ARCH ?= arm
CROSS_COMPILE ?= arm-linux-gnueabihf-
BUILD := $(CURDIR)/build

all: modules

$(BUILD)/.stamp: $(wildcard vendor/* compat/* patches/*) Kbuild
	rm -rf $(BUILD)
	cp -a vendor $(BUILD)
	cp -a compat $(BUILD)/compat
	cp Kbuild $(BUILD)/Kbuild
	rm -f $(BUILD)/Makefile
	set -e; for p in $$(ls patches/*.patch 2>/dev/null | sort); do \
		echo "patch $$p"; patch -s -p1 -d $(BUILD) < $$p; done
	touch $@

modules: $(BUILD)/.stamp
	$(MAKE) -C $(KDIR) M=$(BUILD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules
	$(CROSS_COMPILE)strip --strip-debug -o $(BUILD)/rknandw-s.ko $(BUILD)/rknandw.ko

clean:
	rm -rf $(BUILD)

.PHONY: all modules clean
