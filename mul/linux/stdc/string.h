/**
@file string.h

@brief string.h for the Linux kernel.

@ingroup mulLinuxCstd
*/


#ifndef MUL_LINUX_CSTD_STRING_H_
#define MUL_LINUX_CSTD_STRING_H_

#ifdef __cplusplus
	#include <cstring>
#else  // __cplusplus
	#ifdef __KERNEL__
		#include <linux/string.h>
	#else
		#include <string.h>
	#endif
#endif  // __cplusplus

#endif // MUL_LINUX_CSTD_STRING_H_
