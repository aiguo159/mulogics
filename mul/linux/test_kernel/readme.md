## Test Code in the Kernel

We test code in kernel space by creating (small) kernel modules. Steps:

1. Build the kernel module: go to a particular test directory, run `make`.
2. `insmod name_of_the_module.ko; rmmod name_of_the_module`.
3. Run `dmesg | tail` or `dmesg | less` to check output/logs.

Files:
- readme.md: this one.
- run_all.sh: handy script to load/unload all test kernel modules in a dir.
- c_targets.mk: all C language targets.
- kpp_targets.mk: all cpp language targets.

### ./hello

The classical "Hello World!" program for the kernel.


### ./exp

Use file km_xp.c as a base to test/experiment with various features or libraries.

### ./constructor

Test "mul/base/constructor.h" and "mul/base/constructor_pri.h" in the kernel.

### ./knl_cpp & ./knl_cpp.dbg

Test cpp in the kernel; ./knl_cpp.dbg contains the Makefile with DEBUG defined.

### ./t_base & ./t_base.dbg

Two tests here:
- t_passert_km.c tests passert in the kernel.
- t_base_1.c

### ./opt

Where optimized builds of all targets in c_targets.mk.

### ./dbg

Where "debug" builds of all targets in c_targets.mk.

### ./kpp.opt

Where optimized builds of all targets in kpp_targets.mk.

### ./kpp.dbg

Where "debug" builds of all targets in kpp_targets.mk.
