/*
@file dstr_fns.c

*/

#include "mul/base/constructor.h"
#include "mul/base/constructor_pri.h"
#include "mul/base/xio.h"

#include <linux/kernel.h>

extern int _g_acc;

CONSTRUCTOR(ctrfb)
{
	printk(KERN_INFO "constructor: %s\n", __func__);
}

DESTRUCTOR(dstrx)
{
	printk(KERN_INFO "destructor-%s: %d\n", __func__, _g_acc);
	++_g_acc;
	printk(KERN_INFO "destructor-%s-again: %d\n", __func__, _g_acc);
}

DESTRUCTOR_PRI(pduv, 180)
{
	MUL_PRINTF("here we go: 180: %s\n", __func__);
}
