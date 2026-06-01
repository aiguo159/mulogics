/**
@file xio.h

@brief printf-like and vprintf-like macros that work on both kernel and user
space.


@ingroup mulBase
*/

#ifndef MUL_BASE_XIO_H_
#define MUL_BASE_XIO_H_

#ifdef __KERNEL__

	#ifdef __cplusplus

		#include <stdarg.h>

// There will be a world of pain if one attempts to include linux/printk.h
// or linux/kernel.h in a C++ file. The following is not ideal, but will work.

		#ifndef _SIZE_T
			typedef unsigned long size_t;
			#define _SIZE_T
		#endif

		#ifndef NULL
			#define NULL nullptr
		#endif

		// In earlier versions of the kernel, printk was a function;
		// it is now a macro (v6.12). Though we still have _printk() and
		// vprintk() as functions.
		// @todo: any better solution to work with most versions of Linux?
		extern "C" int _printk(const char *fmt, ...);
		extern "C" int vprintk(const char *fmt, va_list args);

		/// printf-like macro that works on both kernel and user space.
		#define MUL_PRINTF _printk
		/// vprintf-like macro that works on both kernel and user space.
		#define MUL_VPRINTF vprintk

		extern "C" int snprintf(char *str, size_t size, const char *fmt, ...);

	#else  // not __cplusplus

		#include <linux/stddef.h>

		// kernel.h includes linux/types.h, linux/linkage.h, linux/printk.h;
		// declares (v)s(n)printf functions.
		#include <linux/kernel.h>

		// snprintf() family, kernel 6+; available via <linux/kernel.h>.
		//#include <linux/sprintf.h>

		/// printf-like macro that works on both kernel and user space.
		#define MUL_PRINTF printk
		/// vprintf-like macro that works on both kernel and user space.
		#define MUL_VPRINTF vprintk

	#endif

#else  // not __KERNEL__

	#ifdef __cplusplus
		#include <cstdio>
	#else
		#include <stdio.h>
	#endif

	#define MUL_PRINTF printf
	#define MUL_VPRINTF vprintf
#endif

#endif  // MUL_BASE_XIO_H_
