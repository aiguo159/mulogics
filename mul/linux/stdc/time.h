/**
@file time.h

@brief time.h for the Linux kernel.

@ingroup mulLinuxCstd
*/


#ifndef MUL_LINUX_CSTD_TIME_H_
#define MUL_LINUX_CSTD_TIME_H_

#ifdef __cplusplus
	#include <ctime>
#else  // __cplusplus
	#ifdef __KERNEL__
		#include <linux/time.h>
	#else
		#include <time.h>
	#endif
#endif  // __cplusplus

#endif // MUL_LINUX_CSTD_TIME_H_
