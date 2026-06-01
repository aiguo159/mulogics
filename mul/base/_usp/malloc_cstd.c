/*
@file malloc_cstd.c

*/

#include "mul/base/_usp/malloc_cstd.h"

GLOBAL_VAR mulMemAllocator_t g_mulStdMemAllocator =
		MUL_STD_MEM_ALLOCATOR_INIT_G();

GLOBAL_VAR mulAlignedAllocator_t g_mulStdAlignedAllocator =
		MUL_STD_ALIGNED_ALLOCATOR_INIT_G();


void *mul_std_malloc(void *UNUSED_ARG(pd), size_t sz)
{
	return malloc(sz);
}

void mul_std_free(void *UNUSED_ARG(pd), void *ptr)
{
	free(ptr);
}

void *mul_std_aligned_malloc(void *UNUSED_ARG(pd), size_t sz, size_t align)
{
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L) && \
		!defined(__STDC_NO_THREADS__)
	// C11: aligned_alloc requires size to be multiple of alignment
	size_t aligned_sz = (sz + align - 1) & ~(align - 1);
	return aligned_alloc(align, aligned_sz);
#elif _POSIX_C_SOURCE >= 200112L || defined(_XOPEN_SOURCE) && _XOPEN_SOURCE >= 600
	void *ptr = NULL;
	if (posix_memalign(&ptr, align, sz) != 0) {
		return NULL;
	}
	return ptr;
#else
	// Fallback: over-allocate and manually align
	// Store original pointer just before aligned address
	size_t total = sz + align + sizeof(void*);
	void *raw = malloc(total);
	if (!raw) {
		return NULL;
	}
	// Align: skip sizeof(void*) for storing raw, then align
	uintptr_t addr = (uintptr_t)raw + sizeof(void*);
	uintptr_t aligned_addr = (addr + align - 1) & ~(align - 1);
	void *aligned = (void*)aligned_addr;
	// Store original pointer before aligned address
	((void**)aligned)[-1] = raw;
	return aligned;
#endif
}

void mul_std_aligned_free(void *UNUSED_ARG(pd), void *ptr)
{
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L) && \
		!defined(__STDC_NO_THREADS__)
	free(ptr);
#elif _POSIX_C_SOURCE >= 200112L || defined(_XOPEN_SOURCE) && _XOPEN_SOURCE >= 600
	free(ptr);
#else
	// Fallback: retrieve original pointer
	if (ptr) {
		void *raw = ((void**)ptr)[-1];
		free(raw);
	}
#endif
}

#ifdef MUL_SUPPORT_XTRA_MALLOC

void *mul_std_realloc(void *UNUSED_ARG(pd),
		void *ptr, size_t UNUSED_ARG(oldSz), size_t newSz)
{
	return realloc(ptr, newSz);
}

void *mul_std_calloc(void *UNUSED_ARG(pd), size_t num, size_t sz)
{
	return calloc(num, sz);
}

#endif
