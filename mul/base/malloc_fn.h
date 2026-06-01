/**
@file malloc_fn.h

@brief Common memory allocation/de-allocation macros.

@ingroup mulBase
*/

#ifndef MUL_BASE_MALLOC_FN_H_
#define MUL_BASE_MALLOC_FN_H_


#include "mul/base/defs.h"
#include "mul/base/malloc_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern GLOBAL_VAR mulMemAllocator_t g_mulStdMemAllocator;

extern GLOBAL_VAR mulMemAllocator_t *_g_pDftMemAllocator;

/// Sets default memory allocator.
/// @return old allocator.
static inline mulMemAllocator_t *mul_dft_mem_allocator_set(
		mulMemAllocator_t *ma)
{
	if (ma) {
		mulMemAllocator_t *old = _g_pDftMemAllocator;
		_g_pDftMemAllocator = ma;
		return old;
	} else {
		return _g_pDftMemAllocator;
	}
}

#ifdef __cplusplus
}
#endif

#define MUL_RT_PLUGGABLE_MALLOC

#ifdef __KERNEL__

	#ifdef __cplusplus
	// cpp in kernel; link with linux/kpp_support.c.
		extern "C" {
			void *mul_kpp_alloc(size_t sz);
			void mul_kpp_free(void *p);
		#ifdef MUL_SUPPORT_XTRA_MALLOC
			void *mul_kpp_calloc(size_t num, size_t sz);
			void *mul_kpp_realloc(void *ptr, size_t oldSz, size_t newSz);
		#endif
		}
		#define STD_MALLOC(__sz) mul_kpp_alloc(__sz)

		#define STD_MALLOC_T(__type, __sz) ((__type*)STD_MALLOC(__sz))

		#define STD_FREE(__ptr) mul_kpp_free(__ptr)

		#ifdef MUL_SUPPORT_XTRA_MALLOC
			#define STD_CALLOC(__num, __sz) mul_kpp_calloc(__num, __sz)
			#define STD_REALLOC(__ptr, __oldSz, __newSz)  \
				mul_kpp_realloc(__ptr, __oldSz, __newSz)
		#endif

	#else
		#include "mul/linux/kernel/kmalloc.h"

		#define STD_MALLOC(__sz) kmalloc(__sz, GFP_KERNEL)

		#define STD_MALLOC_T(__type, __sz) ((__type*)STD_MALLOC(__sz))

		#define STD_FREE(__ptr) kfree(__ptr)

		#ifdef MUL_SUPPORT_XTRA_MALLOC
			#define STD_CALLOC(__num, __sz) kcalloc(__num, __sz, GFP_KERNEL)
			#define STD_REALLOC(__ptr, __oldSz, __newSz)  \
				mul_knl_realloc(__ptr, __oldSz, __newSz, GFP_KERNEL)
		#endif

	#endif

#else  // defined(__KERNEL__)

	#include <stdlib.h>

	#define STD_MALLOC(__sz) malloc(__sz)

	#define STD_MALLOC_T(__type, __sz) ((__type*)malloc(__sz))

	#define STD_FREE(__ptr) free(__ptr)

	#ifdef MUL_SUPPORT_XTRA_MALLOC
		#define STD_CALLOC(__num, __sz) calloc(__num, __sz)
		#define STD_REALLOC(__ptr, __oldSz, __newSz) realloc(__ptr, __newSz)
	#endif

#endif  // __KERNEL__

#ifdef MUL_RT_PLUGGABLE_MALLOC

	#define MUL_MALLOC(__sz)  \
		(_g_pDftMemAllocator->fn_malloc(_g_pDftMemAllocator->pCtxt, __sz))

	#define MUL_MALLOC_T(__type, __sz) ((__type*)(MUL_MALLOC(__sz)))

	#define MUL_FREE(__ptr)  \
		(_g_pDftMemAllocator->fn_free(_g_pDftMemAllocator->pCtxt, __ptr))

	#ifdef MUL_SUPPORT_XTRA_MALLOC
		#define MUL_CALLOC(__num, __sz)  \
			(_g_pDftMemAllocator->fn_calloc(  \
					_g_pDftMemAllocator->pCtxt, __num, __sz))
		#define MUL_REALLOC(__ptr, __oldSz, __newSz)  \
			(_g_pDftMemAllocator->fn_realloc(  \
					_g_pDftMemAllocator->pCtxt, __ptr, __oldSz, __newSz))
	#endif

#else

	#define MUL_MALLOC STD_MALLOC
	#define MUL_MALLOC_T STD_MALLOC_T
	#define MUL_FREE STD_FREE
	#ifdef MUL_SUPPORT_XTRA_MALLOC
		#define MUL_CALLOC STD_CALLOC
		#define MUL_REALLOC STD_REALLOC
	#endif

#endif  // MUL_RT_PLUGGABLE_MALLOC

#endif  // MUL_BASE_MALLOC_FN_H_

