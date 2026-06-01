# Before including this file, set mulBaseDir -- relative to the Makefile,
# it can't be absolute path.

MUL_BASE_TEST_KNL_PATH := $(shell dirname $(realpath $(lastword $(MAKEFILE_LIST))))
include ${MUL_BASE_TEST_KNL_PATH}/../../../bld/kernel/km_inc.mk
include ${MUL_BASE_TEST_KNL_PATH}/../../../bld/kernel/knl_cpp.mk

mulBaseLnxDir := ../../kernel
mulLinuxKernelDir := ../../kernel

include ${MUL_BASE_TEST_KNL_PATH}/../kernel/c_base_inc.mk
include ${MUL_BASE_TEST_KNL_PATH}/../kernel/kpp_base_inc.mk

obj-m += unit_sanity_kpp.o
unit_sanity_kpp-objs := $(mulUnitKppObjs)  \
	$(mulBaseLnxDir)/kmalloc.o  \
	$(mulBaseLnxDir)/mod_utils.o  \
	$(mulBaseDir)/malloc_fn.o  \
	$(mulBaseDir)/printf_fn.o  \
	$(mulBaseDir)/unit_sanity.cpp.o

obj-m += base_sanity_kpp.o
base_sanity_kpp-objs := $(mulBaseObjs)  \
	$(mulKppObjs)  \
	$(mulBaseDir)/malloc_fn.o  \
	$(mulBaseDir)/printf_fn.o  \
	$(mulBaseDir)/base_sanity.cpp.o  \
	$(mulBaseDir)/base_sanity_main.o

all:
	make VERBOSE=1 -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) modules
_clean:
	make -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) clean
clean: _clean
	rm -f $(mulBaseDir)/*.o $(mulBaseDir)/.*.cmd  \
		$(mulBaseLnxDir)/*.o $(mulBaseLnxDir)/.*.cmd  \
		$(mulBaseDir)/xp/*.o $(mulBaseDir)/xp/.*.cmd  \
		$(mulBaseDir)/log/*.o $(mulBaseDir)/log/.*.cmd  \
		|| true

