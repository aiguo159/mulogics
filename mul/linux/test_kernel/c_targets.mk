# Before including this file, set mulBaseDir -- relative to the Makefile,
# it can't be absolute path.

MUL_BASE_TEST_KNL_PATH := $(shell dirname $(realpath $(lastword $(MAKEFILE_LIST))))
include ${MUL_BASE_TEST_KNL_PATH}/../../../bld/kernel/km_inc.mk

mulBaseLnxDir := ../../kernel

obj-m += km_hello.o
km_hello-objs := ../hello/km_hello.o

obj-m += km_exp.o
km_exp-objs := ../exp/km_exp.o

obj-m += tiny_unit_sanity.o
tiny_unit_sanity-objs := $(mulBaseDir)/tiny_unit_sanity.o

obj-m += atomic_unit.o
atomic_unit-objs := $(mulBaseDir)/xp/atomic_unit.o

obj-m += dbg_sanity.o
dbg_sanity-objs := $(mulBaseDir)/dbg_sanity.o

obj-m += dummy_fn_sanity.o
dummy_fn_sanity-objs := $(mulBaseDir)/dummy_fn_sanity.o

obj-m += buf_printf_sanity.o
buf_printf_sanity-objs := $(mulBaseDir)/buf_printf_sanity.o  \
	$(mulBaseDir)/buf_printf.o  \
	$(mulBaseDir)/printf_fn.o

obj-m += sl_list_unit.o
sl_list_unit-objs := $(mulBaseDir)/sl_list_unit.o

obj-m += constructor_unit.o
constructor_unit-objs := $(mulBaseDir)/constructor_unit.o  \
	$(mulBaseLnxDir)/constructor.o  \
	$(mulBaseLnxDir)/mod_utils.o

obj-m += constructor_pri_unit.o
constructor_pri_unit-objs := $(mulBaseDir)/constructor_pri_unit.o  \
	$(mulBaseDir)/constructor_pri.o  \
	$(mulBaseDir)/constructor_pri_unit_fns.o  \
	$(mulBaseLnxDir)/constructor.o  \
	$(mulBaseLnxDir)/mod_utils.o

obj-m += unit_core_pass.o
unit_core_pass-objs := $(mulBaseDir)/unit_core_pass.o  \
	$(mulBaseDir)/unit_core.o

obj-m += unit_core_sanity.o
unit_core_sanity-objs := $(mulBaseDir)/unit_core_sanity.o  \
	$(mulBaseDir)/unit_core.o

obj-m += unit_sanity.o
unit_sanity-objs := $(mulBaseDir)/unit_sanity.o  \
	$(mulBaseLnxDir)/constructor.o  \
	$(mulBaseLnxDir)/kmalloc.o  \
	$(mulBaseLnxDir)/mod_utils.o  \
	$(mulBaseLnxDir)/unit_main.o  \
	$(mulBaseDir)/malloc_fn.o  \
	$(mulBaseDir)/printf_fn.o  \
	$(mulBaseDir)/unit_core.o  \
	$(mulBaseDir)/unit.o

obj-m += log_printf_sanity.o
log_printf_sanity-objs := $(mulBaseDir)/buf_printf.o  \
	$(mulBaseDir)/log.o  \
	$(mulBaseDir)/log_common.o  \
	$(mulBaseDir)/log/log_strip_sanity.o  \
	$(mulBaseDir)/log/logger_printf_sanity.o  \
	$(mulBaseDir)/log/logger_printf.o  \
	$(mulBaseDir)/log/tag_fn.o

#include ${MUL_BASE_TEST_KNL_PATH}/../linux/c_base_inc.mk

all:
	make VERBOSE=1 -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) modules
_clean:
	make -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) clean
clean: _clean
	rm -f $(mulBaseDir)/*.o $(mulBaseDir)/.*.cmd  \
		../hello/*.o ../hello/.*.cmd  \
		../exp/*.o ../exp/.*.cmd  \
		$(mulBaseLnxDir)/*.o $(mulBaseLnxDir)/.*.cmd  \
		$(mulBaseDir)/xp/*.o $(mulBaseDir)/xp/.*.cmd  \
		$(mulBaseDir)/log/*.o $(mulBaseDir)/log/.*.cmd  \
		|| true

