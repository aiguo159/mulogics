_THIS_DIR := $(shell dirname $(realpath $(lastword $(MAKEFILE_LIST))))
MUX_ROOT := $(abspath $(dir $(_THIS_DIR)/../../../../))

_MUX_T_BASE_CFLAGS := -isystem $(MUX_ROOT)/mul/linux/stdc

_MUX_T_BASE_CFLAGS += -std=gnu11 -Wno-declaration-after-statement -I${MUX_ROOT}
EXTRA_CFLAGS += $(_MUX_T_BASE_CFLAGS)
ccflags-y += $(_MUX_T_BASE_CFLAGS)

BASE_TSRC := ../t_base
BASE_LSRC = ../../../base
BASE_KSRC = ../../kernel

obj-m += t_passert.o
t_passert-objs := $(BASE_TSRC)/t_passert_km.o \
	$(BASE_LSRC)/passert.o \
	$(BASE_LSRC)/printf_fn.o \
	$(BASE_KSRC)/kmalloc.o

obj-m += t_base_k1.o
t_base_k1-objs := $(BASE_TSRC)/t_base_1.o  \
	$(BASE_LSRC)/constructor_pri.o  \
	$(BASE_KSRC)/constructor.o  \
	$(BASE_KSRC)/mod_utils.o  \
	$(BASE_LSRC)/buf_printf.o  \
	$(BASE_LSRC)/printf_fn.o  \

all:
	make -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) modules
_clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
clean: _clean
	rm -f $(BASE_LSRC)/*.o $(BASE_LSRC)/.*.cmd  \
		$(BASE_KSRC)/*.o $(BASE_KSRC)/.*.cmd  \
		$(BASE_TSRC)/*.o $(BASE_TSRC)/.*.cmd  \
		|| true

