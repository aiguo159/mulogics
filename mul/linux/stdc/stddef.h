/**
@file stddef.h

@brief stddef.h for the Linux kernel.

@ingroup mulLinuxStdC
*/


#ifndef MUL_LINUX_STDC_STDDEF_H_
#define MUL_LINUX_STDC_STDDEF_H_

#ifdef __KERNEL__
	#ifdef __cplusplus
		#define true _K_TRUE
		#define false _K_FALSE
		#include <linux/stddef.h>
		#undef true
		#undef false
	#else
		#include <linux/stddef.h>
	#endif
#else
	#ifdef __cplusplus
		#include <cstddef>
	#else
		#include <stddef.h>
	#endif
#endif

#endif // MUL_LINUX_STDC_STDDEF_H_
