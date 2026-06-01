/*
@file knl_bug.c

Warp up kernel WARN() and WAR_ON() macros in C functions to be called in C++
code where kernel headers can't e included directly.

*/

#include <asm/bug.h>
#include <linux/printk.h>

#ifdef __KERNEL__

void lnx_knl_warn(void)
{
	__WARN();
}

void lnx_knl_bug(void)
{
	BUG();
}

void lnx_knl_warn_msg(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vprintk(fmt, args);
	va_end(args);
	__WARN();
}

void lnx_knl_bug_msg(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vprintk(fmt, args);
	va_end(args);
	BUG();
}

#endif  // __KERNEL__
