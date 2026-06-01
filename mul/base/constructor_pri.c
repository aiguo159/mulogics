/*
@file constructor_pri.c

*/

#include "mul/base/constructor_pri.h"

#if defined(_MSC_VER) || defined(__KERNEL__)

GLOBAL_VAR slListHead_t _g_mulDestructorEntListHead =
		SL_LIST_HEAD_INITIALIZER();

#endif

#ifdef _MSC_VER

GLOBAL_VAR slListHead_t _g_mulConstructorEntListHead =
		SL_LIST_HEAD_INITIALIZER();

// @todo: how can we make sure this runs before all other constructors?
CONSTRUCTOR(_mul_constructor_pri_run)
{
	constructor_list_run(&_g_mulConstructorEntListHead);
}

// @todo: how can we make sure this runs after all other destructors?
DESTRUCTOR(_mul_destructor_pri_run)
{
	constructor_list_run(&_g_mulDestructorEntListHead);
}

#endif

#ifdef __KERNEL__

#include <asm/atomic.h>
#include <linux/module.h>

static atomic_t _mulPriDesFnHasRun = ATOMIC_INIT(0);

void mul_destructor_pri_run(void)
{
	int hasRun = 0;
	DBG_ONLY(printk(KERN_INFO "to run priority destructors: %d\n",
			atomic_read(&_mulPriDesFnHasRun));)
	if (atomic_try_cmpxchg(&_mulPriDesFnHasRun, &hasRun, 1)) {
		constructor_list_run(&_g_mulDestructorEntListHead);
	}
}

#endif
