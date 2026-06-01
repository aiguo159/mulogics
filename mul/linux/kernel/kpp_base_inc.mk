# Before including this file, set:
#   mulBaseDir -- relative path to mul/base from the Makefile
#   mulLinuxKernelDir -- relative path to mul/linux/kernel from the Makefile

$(info mulBaseDir: $(mulBaseDir))
$(info mulLinuxKernelDir: $(mulLinuxKernelDir))

KNL_LINUX_INC_PATH := /usr/src/linux-headers-$(shell uname -r)/include
EXTRA_CFLAGS += -I$(KNL_LINUX_INC_PATH)

mulKppObjs :=  \
	$(mulLinuxKernelDir)/knl_bug.o  \
	$(mulLinuxKernelDir)/kmalloc.o  \
	$(mulLinuxKernelDir)/kpp_rt.cpp.o  \
	$(mulLinuxKernelDir)/kpp_support.o  \
	$(mulLinuxKernelDir)/mod_utils.o

mulUnitKppObjs := $(mulKppObjs)  \
	$(mulLinuxKernelDir)/constructor.o \
	$(mulLinuxKernelDir)/unit_main_kpp.o  \
	$(mulBaseDir)/constructor_pri.o  \
	$(mulBaseDir)/unit_core.o  \
	$(mulBaseDir)/unit.o

