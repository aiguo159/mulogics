## mul Kernel Testing

**TODO**: how to make build process generate obj files outside of the source tree? The "O" option for kernel build doesn't work for out-of-tree kernel module build. Currently, an alternative solution is used:: copy all source files to a different location outside of tree and build there.

### Out-of-Tree Build

Run `make knl-opt` or  `make knl-dbg` at the root of mux -- which will make copies of the whole source tree and build there. Run `make clean_kb` to clean kernel build output.

**Warning**: kernel test generates obj files in the tree and pollutes it when doing make in the original source tree.

### mul/linux

Go to mul/linux/test_kernel/,
- opt/: optimized build
- dbg/: debug build

Type `make` to build kernel modules, and `make clean` to clean up, in each directory.

Before running tests, do `tail -f /var/log/syslog` in a different console to watch output from tests. Run `insmod` with root privilege to run test and `rmmod` to remove modules. Or run `../run_all.sh` to test all modules.

### Build Files

- mul/km_inc.mk: top level, setup global shared flags
- mul/linux/kernel/c_base_inc.mk: list of objs for using mul base in Linux kernel.
- mul/linux/kernel/kpp_base_inc.mk: list of objs for using C++ in Linux kernel..
- opt/Makefile and dbg/Makefile under mul/linux/test_kernel/: setup optimization and
debug flags respectively, includes upper level target file.
