THIS_DIR:=$(shell dirname $(realpath $(lastword $(MAKEFILE_LIST))))

KNL_LINUX_INC_PATH := /usr/src/linux-headers-$(shell uname -r)/include
_MUX_CONSTRUCTOR_CFLAGS := -I$(KNL_LINUX_INC_PATH) -isystem ${THIS_DIR}/../../../../mul/linux/stdc

ROOT_DIR = ../../../base/
_MUX_CONSTRUCTOR_CFLAGS += -std=gnu11 -Wno-declaration-after-statement  \
		-I${THIS_DIR}/../../ -I${THIS_DIR}/../../../../
EXTRA_CFLAGS += $(_MUX_CONSTRUCTOR_CFLAGS)
ccflags-y += $(_MUX_CONSTRUCTOR_CFLAGS)

BASE_SRC = $(ROOT_DIR)
BASE_KSRC = ../../kernel

obj-m += t_knl_cnstr.o
t_knl_cnstr-objs := t_constructor.o  \
	cons_fns.o  \
	$(ROOT_DIR)/constructor_pri_unit_fns.o  \
	$(ROOT_DIR)/constructor_pri.o  \
	$(BASE_KSRC)/constructor.o  \
	$(BASE_KSRC)/mod_utils.o

	# Also link with this if mul_constructors_run() and/or mul_destructors_run()
	# are invoked.
	#$(BASE_KSRC)/constructor.o

all:
	make -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) modules
_clean:
	make -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) clean
clean: _clean
	rm -f *.o .*.cmd  \
		$(BASE_KSRC)/mod_utils.o $(BASE_KSRC)/.mod_utils.o.cmd  \
		$(ROOT_DIR)/constructor_pri_unit_fns.o  \
		$(ROOT_DIR)/.constructor_pri_unit_fns.o.cmd  \
		$(ROOT_DIR)/constructor_pri.o $(ROOT_DIR)/.constructor_pri.o.cmd  \
		|| true

