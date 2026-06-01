# To use cpp in kernel module:
# 1. Include this file in kernel module make file.
# 2. For cpp file xx.cpp, add xx.cpp.o in obj file list.
#
# History:
# - Around kernel 5.8+: Need to create .xxx.o.cmd files for kbuild.
# - Around kernel 6.x+: Need to manually specify kernel include paths because
#   kbuild's LINUXINCLUDE is not directly accessible in pattern rules, and the
#   include structure became more complex (compiler-version.h, generated/ dirs).

_MUX_BLD_KNL_PATH:=$(shell dirname $(realpath $(lastword $(MAKEFILE_LIST))))
include ${_MUX_BLD_KNL_PATH}/km_inc.mk

# Kernel build directory - where headers and generated files are located
KBUILD_DIR := /lib/modules/$(shell uname -r)/build

# Detect architecture (SRCARCH) - mirrors kernel's arch detection logic
# uname -m returns: x86_64, i386, i686, aarch64, arm, etc.
# SRCARCH is what the kernel uses: x86, arm64, arm, etc.
UNAME_M := $(shell uname -m)
ifeq ($(UNAME_M),x86_64)
  SRCARCH := x86
else ifeq ($(UNAME_M),i386)
  SRCARCH := x86
else ifeq ($(UNAME_M),i686)
  SRCARCH := x86
else ifeq ($(UNAME_M),aarch64)
  SRCARCH := arm64
else ifeq ($(UNAME_M),arm)
  SRCARCH := arm
else ifeq ($(UNAME_M),riscv64)
  SRCARCH := riscv
else ifeq ($(UNAME_M),ppc64le)
  SRCARCH := powerpc
else ifeq ($(UNAME_M),ppc64)
  SRCARCH := powerpc
else ifeq ($(UNAME_M),s390x)
  SRCARCH := s390
else
  # Fallback: use uname -m directly (may not work for all archs)
  SRCARCH := $(UNAME_M)
endif

# Construct LINUXINCLUDE equivalent for C++ compilation.
# This mirrors what kbuild does in scripts/Makefile.lib:
#   c_flags = ... $(NOSTDINC_FLAGS) $(LINUXINCLUDE) ...
#
# The kbuild LINUXINCLUDE is:
#   -I$(srctree)/arch/$(SRCARCH)/include
#   -I$(objtree)/arch/$(SRCARCH)/include/generated
#   -I$(srctree)/include (if out-of-tree)
#   -I$(objtree)/include
#   $(USERINCLUDE)
#
# For external modules, srctree points to the kernel source/headers,
# and objtree points to the build output (same as srctree for distro kernels).

# Use -isystem to suppress warnings from kernel headers
KNL_LINUXINCLUDE := \
	-isystem $(KBUILD_DIR)/arch/$(SRCARCH)/include \
	-isystem $(KBUILD_DIR)/arch/$(SRCARCH)/include/generated \
	-isystem $(KBUILD_DIR)/include \
	-isystem $(KBUILD_DIR)/arch/$(SRCARCH)/include/uapi \
	-isystem $(KBUILD_DIR)/arch/$(SRCARCH)/include/generated/uapi \
	-isystem $(KBUILD_DIR)/include/uapi \
	-isystem $(KBUILD_DIR)/include/generated/uapi

# Required force-includes for kernel builds.
# These are included via -include in kbuild's c_flags.
# Note: compiler-version.h was added in kernel 5.15, so check if it exists.
KNL_FORCE_INCLUDES :=
ifneq ($(wildcard $(KBUILD_DIR)/include/linux/compiler-version.h),)
KNL_FORCE_INCLUDES += -include $(KBUILD_DIR)/include/linux/compiler-version.h
endif
KNL_FORCE_INCLUDES += \
	-include $(KBUILD_DIR)/include/linux/kconfig.h \
	-include $(KBUILD_DIR)/include/linux/compiler_types.h

# Ubuntu-specific include (may not exist on other distros)
ifneq ($(wildcard $(KBUILD_DIR)/ubuntu/include),)
KNL_LINUXINCLUDE += -isystem $(KBUILD_DIR)/ubuntu/include
endif

# Legacy manual paths (kept for backwards compatibility, can be removed)
# KNL_LINUX_INC_PATH := /usr/src/linux-headers-$(shell uname -r)/include
# KNL_ARCH_INC_PATH := /usr/src/linux-headers-$(shell uname -r)/arch/$(SRCARCH)/include

EXTRA_CPPFLAGS += -fno-pic -I$(MUX_ROOT) \
	$(KNL_LINUXINCLUDE) \
	$(KNL_FORCE_INCLUDES)

# Note: $(MUX_ROOT)/asm-gen-inc is no longer needed if KNL_LINUXINCLUDE
# properly includes arch/$(SRCARCH)/include/generated

#all_c_flags  = $(c_flags)
all_c_flags += $(KBUILD_CFLAGS)
# Remove kernel build flags that are not applicable to C++.
cxx-selected-flags = $(shell echo $(all_c_flags) \
		| sed s/-Werror=strict-prototypes//g \
		| sed s/-Wmissing-prototypes//g \
		| sed s/-Werror=implicit-function-declaration//g \
		| sed s/-Werror=implicit-int//g \
		| sed s/-Wno-override-init//g \
		| sed s/-Werror=incompatible-pointer-types//g \
		| sed s/-Werror=designated-init//g \
		| sed s/-Wstrict-prototypes//g \
		| sed s/-Wdeclaration-after-statement//g \
		| sed s/-Wno-pointer-sign//g \
		| sed 's/-std=gnu90//g' \
		| sed 's/-std=gnu89//g' \
		| sed 's/-std=gnu11//g')

#		| sed s/-D\"KBUILD.\"//g

# Add "-v" option to show include paths among others.
# Add C++ specific flags: disable cpp features that can't be supported in kernel.
cxxflags = $(cxx-selected-flags)  \
		-Wall  \
		-Wno-missing-declarations  \
		-fno-rtti  \
		-fno-exceptions  \
		-fno-builtin  \
		-nostdlib  \
		-nostdlib++  \
		-std=c++20  \
		-D__KERNEL__  \
		-isystem $(MUX_ROOT)/mul/linux/stdc++

%.cpp.o: %.cpp
	@echo $(cxx-selected-flags)
	#@$(HOSTCXX) $(cxxflags) $(EXTRA_CPPFLAGS) -c $< -o $@
	@$(HOSTCXX) $(cxxflags) $(EXTRA_CPPFLAGS) -c $< -o $@
	# Create empty xxx.cpp.o.cmd file; needed since around 5.8.
	touch $(abspath $(dir $@))/.$(notdir $@).cmd

# Better way to have .cxx and .cc follow the same rule as .cpp?
%.cxx.o: %.cxx
	@echo $(cxx-selected-flags)
	@$(HOSTCXX) $(cxxflags) $(EXTRA_CPPFLAGS) -c $< -o $@
	# Create empty xxx.cxx.o.cmd file; needed since around 5.8.
	touch $(abspath $(dir $@))/.$(notdir $@).cmd

%.cc.o: %.cc
	@echo $(cxx-selected-flags)
	@$(HOSTCXX) $(cxxflags) $(EXTRA_CPPFLAGS) -c $< -o $@
	# Create empty xxx.cc.o.cmd file; needed since around 5.8.
	touch $(abspath $(dir $@))/.$(notdir $@).cmd
