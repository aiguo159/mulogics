/**
@file malloc_cstd.h

Extended malloc/free functions using C standard memory functions.

*/

///@ingroup mulBase

#ifndef MUL_BASE_MALLOC_CSTD_H_
#define MUL_BASE_MALLOC_CSTD_H_

#include <stdlib.h>

#include "mul/base/defs.h"
#include "mul/base/malloc_types.h"
#include "mul/base/usp_only.h"

#ifdef __cplusplus
extern "C" {
#endif

void *mul_std_malloc(void *UNUSED_ARG(pd), size_t sz);

void mul_std_free(void *UNUSED_ARG(pd), void *ptr);

/// Aligned memory allocation using C11 aligned_alloc or POSIX posix_memalign.
/// @param pd    Unused context pointer
/// @param sz    Size in bytes
/// @param align Required alignment (must be power of 2, >= sizeof(void*))
/// @return Aligned pointer, or NULL on failure
void *mul_std_aligned_malloc(void *UNUSED_ARG(pd), size_t sz, size_t align);

/// Free memory allocated by mul_std_aligned_malloc.
/// Uses standard free() since aligned_alloc/posix_memalign are compatible.
void mul_std_aligned_free(void *UNUSED_ARG(pd), void *ptr);

#ifdef MUL_SUPPORT_XTRA_MALLOC

void *mul_std_realloc(void *UNUSED_ARG(pd),
		void *ptr, size_t UNUSED_ARG(oldSz), size_t newSz);

void *mul_std_calloc(void *UNUSED_ARG(pd), size_t num, size_t sz);

#define MUL_STD_MEM_ALLOCATOR_INIT_G() \
MUL_MEM_ALLOCATOR_INIT_G("stdMemAllocator",  \
		"memory allocator using C standard malloc/calloc/free/realloc",  \
		0, mul_std_malloc, mul_std_free, mul_std_calloc, mul_std_realloc)
#else

#define MUL_STD_MEM_ALLOCATOR_INIT_G() \
MUL_MEM_ALLOCATOR_INIT_G("stdMemAllocator",  \
		"memory allocator using C standard malloc/calloc/free/realloc",  \
		0, mul_std_malloc, mul_std_free)
#endif

#define MUL_STD_MEM_ALLOCATOR_INIT (mulMemAllocator_t)MUL_STD_MEM_ALLOCATOR_INIT

/// Global instance of a C standard based memory allocator.
//  Should be the only one that you ever nedd.
extern GLOBAL_VAR mulMemAllocator_t g_mulStdMemAllocator;

#define MUL_STD_ALIGNED_ALLOCATOR_INIT_G()  \
MUL_ALIGNED_ALLOCATOR_INIT_G("stdAlignedAllocator",  \
		"aligned allocator using C11 aligned_alloc or POSIX posix_memalign",  \
		0, mul_std_aligned_malloc, mul_std_aligned_free)

#define MUL_STD_ALIGNED_ALLOCATOR_INIT  \
	(mulAlignedAllocator_t)MUL_STD_ALIGNED_ALLOCATOR_INIT_G()

/// Global instance of a C standard based aligned memory allocator.
extern GLOBAL_VAR mulAlignedAllocator_t g_mulStdAlignedAllocator;

#ifdef __cplusplus
}
#endif

#endif // MUL_BASE_MALLOC_CSTD_H_
