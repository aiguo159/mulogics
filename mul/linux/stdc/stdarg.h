/**
@file stdarg.h

@brief stdarg.h for the Linux kernel.

@ingroup mulLinuxStdC
*/


#ifndef MUL_LINUX_STDC_STDARG_H_
#define MUL_LINUX_STDC_STDARG_H_

#ifdef __cplusplus
	#include <cstdarg>
#else  // __cplusplus
	#ifdef __KERNEL__
		#include <linux/stdarg.h>
	#else
		#include <stdarg.h>
	#endif
#endif  // __cplusplus

#endif // MUL_LINUX_STDC_STDARG_H_
