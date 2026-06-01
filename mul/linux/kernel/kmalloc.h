/**
@file kmalloc.h

Extended malloc/free functions using kernel memory functions.

@ingroup mulLnxKnl
*/

#ifndef MUL_LINUX_KERNEL_KMALLOC_H_
#define MUL_LINUX_KERNEL_KMALLOC_H_

#include "mul/linux/kernel/kernel_only.h"

#include <linux/slab.h>

#include "mul/base/defs.h"
#include "mul/base/malloc_types.h"

typedef struct {
	gfp_t flags;
} mulKMallocCtxt_t;


static inline void mul_kallocator_set_flags(mulMemAllocator_t *ma, gfp_t flags)
{
	((mulKMallocCtxt_t*)(ma->pCtxt))->flags = flags;
}

static inline void *mul_kmalloc(void *pd, size_t sz)
{
	return kmalloc(sz, ((mulKMallocCtxt_t*)pd)->flags);
}

static inline void mul_kfree(void *UNUSED_ARG(pd), void *ptr)
{
	kfree(ptr);
}

#ifdef MUL_SUPPORT_XTRA_MALLOC

static inline void *mul_kcalloc(void *pd, size_t num,
		size_t sz)
{
	return kcalloc(num, sz, ((mulKMallocCtxt_t*)pd)->flags);
}

/// Gets the min of 2 values; may have side-effect.
#define __MIN_OF(__x, __y) ((__x)<(__y)?(__x):(__y))

static inline void *mul_knl_realloc(
		void *ptr, size_t oldSz, size_t newSz, gfp_t flags)
{
	void *buf = kmalloc(newSz, flags);
	if (buf && ptr) {
		memcpy(buf, ptr, __MIN_OF(oldSz, newSz));
		kfree(ptr);
	}

	return buf;
}

static inline void *mul_krealloc(
		void *pd, void *ptr, size_t oldSz, size_t newSz)
{
	return mul_knl_realloc(ptr, oldSz, newSz, ((mulKMallocCtxt_t*)pd)->flags);
}

#define MUL_KMEM_ALLOCATOR_INIT(__name, __desp, __pCtxt)  \
MUL_MEM_ALLOCATOR_INIT(__name, __desp,  \
		__pCtxt, mul_kmalloc, mul_kcalloc, mul_kfree, mul_krealloc)

#else

#define MUL_KMEM_ALLOCATOR_INIT(__name, __desp, __pCtxt)  \
MUL_MEM_ALLOCATOR_INIT(__name, __desp, __pCtxt, mul_kmalloc, mul_kfree)

#endif

/// Global instance of a kernel malloc with GFP_USER flag.
extern GLOBAL_VAR mulMemAllocator_t g_mulStdMemAllocator;

/// Global instance of a kernel malloc with GFP_KERNEL flag.
extern GLOBAL_VAR mulMemAllocator_t g_mulKMemAllocUsr;

// ============================================================================
// Aligned Allocation for Kernel
// ============================================================================

/// Aligned memory allocation for kernel.
/// Uses over-allocation with manual alignment since kernel lacks aligned_alloc.
/// @param pd    Context with GFP flags
/// @param sz    Size in bytes
/// @param align Required alignment (must be power of 2)
/// @return Aligned pointer, or NULL on failure
static inline void *mul_kaligned_malloc(void *pd, size_t sz, size_t align)
{
	gfp_t flags = ((mulKMallocCtxt_t*)pd)->flags;

	// For power-of-2 sizes where size >= align, kmalloc already provides
	// natural alignment
	if (sz >= align && (sz & (sz - 1)) == 0) {
		return kmalloc(sz, flags);
	}

	// Over-allocate and manually align
	// Store original pointer just before aligned address
	size_t total = sz + align + sizeof(void*);
	void *raw = kmalloc(total, flags);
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
}

/// Free memory allocated by mul_kaligned_malloc.
/// Retrieves original pointer stored before aligned address.
static inline void mul_kaligned_free(void *UNUSED_ARG(pd), void *ptr)
{
	if (ptr) {
		void *raw = ((void**)ptr)[-1];
		kfree(raw);
	}
}

#define MUL_KALIGNED_ALLOCATOR_INIT(__name, __desp, __pCtxt)  \
MUL_ALIGNED_ALLOCATOR_INIT(__name, __desp,  \
		__pCtxt, mul_kaligned_malloc, mul_kaligned_free)

/// Global instance of a kernel aligned allocator with GFP_KERNEL flag.
extern GLOBAL_VAR mulAlignedAllocator_t g_mulKAlignedAllocKernel;

#endif // MUL_LINUX_KERNEL_KMALLOC_H_

