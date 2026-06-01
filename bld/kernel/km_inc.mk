# Makefile segment to be included in kernel module build files to setup the
# root dir for mux source and compiling flags.

# Get absolute path of this file -- at the root of all.
_MUX_BLD_KNL_PATH := $(realpath $(lastword $(MAKEFILE_LIST)))
MUX_ROOT := $(abspath $(dir $(_MUX_BLD_KNL_PATH)/../../../))
$(info Top dir: ${MUX_ROOT})

# linux/ headers; automatically added by kbuild
#KNL_LINUX_INC_PATH := /usr/src/linux-headers-$(shell uname -r)/include

# Our version of std C headers for the kernel.
KNL_CSTD_INC_PATH := $(MUX_ROOT)/mul/linux/stdc
#$(info cstd dir: ${KNL_CSTD_INC_PATH})
_MUX_KM_CFLAGS := -isystem $(KNL_CSTD_INC_PATH)

# Default kernel buil uses '-std=gnu89', override that with gnu11.
# We want c11, but that will cause compile errors all over the places.
_MUX_KM_CFLAGS += -fno-pic -Wno-declaration-after-statement  \
		-Wno-missing-prototypes  \
		-Wno-missing-declarations  \
		-std=gnu11  \
		-I$(MUX_ROOT)

EXTRA_CFLAGS += $(_MUX_KM_CFLAGS)
ccflags-y += $(_MUX_KM_CFLAGS)
