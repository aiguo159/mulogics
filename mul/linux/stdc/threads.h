/**
@file threads.h

@brief threads.h for the Linux kernel.

@ingroup mulLinuxCstd
*/


#ifndef MUL_LINUX_CSTD_THREADS_H_
#define MUL_LINUX_CSTD_THREADS_H_

#ifdef __cplusplus
	#include <cthreads>
#else  // __cplusplus
	#ifdef __KERNEL__
		//
	#else
		#include <threads.h>
	#endif
#endif  // __cplusplus

#endif // MUL_LINUX_CSTD_THREADS_H_
