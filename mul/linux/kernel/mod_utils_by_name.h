/**
@file mod_utils_by_name.h

@ingroup mulLnxKnl

*/

#ifndef MUL_LINUX_KERNEL_FIND_MOD_H_
#define MUL_LINUX_KERNEL_FIND_MOD_H_

#include "mul/linux/kernel/mod_utils.h"

// Maybe one day we will make this work in cpp code as well.
#ifdef __cplusplus
extern "C" {
#endif

// GPL only because of find_module().
/// Find the index of the section named sec_name in the symbol table of the
/// module named mod_name.
static int kmod_find_sec_by_name(const char *mod_name, const char *sec_name)
{
	return kmod_find_sec_of(find_module(mod_name), sec_name);
}

// GPL only because of find_module.
/// Finds the module named mod_name and prints out its symbols.
static inline void kmod_print_symbols_of(const char *mod_name)
{
	struct module *mod = find_module(mod_name);
	if (mod) {
		kmod_print_symbols(mod);
	} else {
		printk(KERN_WARNING "there is no such module: %s\n",  mod_name);
	}
}

#ifdef __cplusplus
}
#endif

#endif  // MUL_LINUX_KERNEL_FIND_MOD_H_

