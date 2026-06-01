# Before including this file, set:
#   mulBaseDir -- relative path to mul/base from the Makefile
#   mulLinuxKernelDir -- relative path to mul/linux/kernel from the Makefile

$(info mulBaseDir: $(mulBaseDir))
$(info mulLinuxKernelDir: $(mulLinuxKernelDir))

KNL_LINUX_INC_PATH := /usr/src/linux-headers-$(shell uname -r)/include
EXTRA_CFLAGS += -I$(KNL_LINUX_INC_PATH)

mulBaseObjs :=  \
	$(mulLinuxKernelDir)/constructor.o  \
	$(mulLinuxKernelDir)/kmalloc.o  \
	$(mulLinuxKernelDir)/mod_utils.o  \
	$(mulBaseDir)/buf_printf.o  \
	$(mulBaseDir)/constructor_pri.o  \
	$(mulBaseDir)/dummy_fn.o  \
	$(mulBaseDir)/malloc_fn.o  \
	$(mulBaseDir)/passert.o  \
	$(mulBaseDir)/printf_fn.o

mulUnitObjs :=  \
	$(mulLinuxKernelDir)/constructor.o \
	$(mulLinuxKernelDir)/unit_main.o  \
	$(mulBaseDir)/unit_core.o  \
	$(mulBaseDir)/unit.o

