/**
@defgroup mulLnxKnl Linux Kernel
@ingroup mulLinux
*/

/**
@file mod_utils.h

@ingroup mulLinux

*/

#ifndef MUL_BASE_LINUX_MOD_UTILS_H_
#define MUL_BASE_LINUX_MOD_UTILS_H_

#include <linux/module.h>

// Maybe one day we will make this work in cpp code as well.
#ifdef __cplusplus
extern "C" {
#endif

/// Find the index of the section named sec_name in the symbol table of the
/// given module mod.
int kmod_find_sec_of(const struct module *mod, const char *sec_name);

/// Print out symbols of kernel module mod.
void kmod_print_symbols(const struct module *mod);

/// Print list of symbols of the running kernel module.
void kmod_print_symbols_this(void);

/// Run all functions in the .init section.
/// @return the number of functions run.
/// @param force:
///   - if non-0, will run all functions even if they have run before;
///   - if 0, will only run .init functions if they haven't run already.
int kmod_run_init(int force);

/// Run all functions in the .fini section.
/// @return the number of functions run.
/// @param force:
///   - if non-0, will run all functions even if they have run before;
///   - if 0, will only run .fini functions if they haven't run already.
int kmod_run_fini(int force);

/// Run all functions the names of which match the given prefix.
/// @return the number of functions run.
/// @param sPfx: prefix to match.
/// @param len: length of the prefix.
int kmod_run_fn_pfx(const char *sPfx, unsigned int len);

#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE_LINUX_MOD_UTILS_H_

