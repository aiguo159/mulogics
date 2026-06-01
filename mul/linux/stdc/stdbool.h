/**
@file stdbool.h

@brief standard bool type for the Linux kernel.

@ingroup mulLinuxStdC
*/


#ifndef MUL_LINUX_STDC_STDBOOL_H_
#define MUL_LINUX_STDC_STDBOOL_H_

// bool is native in C++

#ifndef __cplusplus

	#if (defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L))  // GCC
		#ifdef __KERNEL__
			#include <linux/types.h>
		#else
			#include <stdbool.h>
		#endif
	#else
		#if (defined(_MSC_VER) && (_MSC_VER >= 1900))
			#include <stdbool.h>
		#else

			#error "compiler doesn't support C99 or newer"

		#endif  // older than C99

	#endif

#endif  // __cplusplus

#endif // MUL_LINUX_STDC_STDBOOL_H_
