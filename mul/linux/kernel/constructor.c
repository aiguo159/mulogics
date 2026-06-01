/*
@file constructor.c

*/

#include <linux/kernel.h>
#include <linux/module.h>

#include "mul/base/constructor.h"
#include "mul/linux/kernel/mod_utils.h"

void mul_constructors_run(void)
{
	kmod_run_init(0);
}

void mul_destructors_run(void)
{
	// When cpp support is enabled, under certain conditions (e.g., there is
	// only one destructor function defined; maybe some other conditions),
	// the fini section contains entries that can't be invoked as functions
	// and will crash.
	// The workaround will run the destructors via their function name prefix.
#ifdef MUL_KPP_FINI_BUG_WORKAROUND
	// Make sure this matches what used in "mul/base/constructor.h".
	static const char mulDestrFnPfx[] = "WK_mul_destr_";
	kmod_run_fn_pfx(mulDestrFnPfx, sizeof(mulDestrFnPfx) - 1);
#else
	kmod_run_fini(0);
#endif
}
