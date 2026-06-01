/*
@file kmalloc.c


*/

#include "mul/linux/kernel/kmalloc.h"

GLOBAL_VAR mulKMallocCtxt_t _g_mulKmallocFlagUser = { .flags = GFP_USER };

GLOBAL_VAR mulKMallocCtxt_t _g_mulKmallocFlagKernel = { .flags = GFP_KERNEL };

GLOBAL_VAR mulMemAllocator_t g_mulKMemAllocKernel = MUL_KMEM_ALLOCATOR_INIT(
		"knlKMemAllocator",
		"memory allocator using kmalloc/kfree",
		&_g_mulKmallocFlagUser);

GLOBAL_VAR mulMemAllocator_t g_mulStdMemAllocator = MUL_KMEM_ALLOCATOR_INIT(
		"usrKMemAllocator",
		"memory allocator using kmalloc/kfree",
		&_g_mulKmallocFlagKernel);

GLOBAL_VAR mulAlignedAllocator_t g_mulKAlignedAllocKernel =
		MUL_KALIGNED_ALLOCATOR_INIT(
		"knlAlignedAllocator",
		"aligned allocator using kmalloc with manual alignment",
		&_g_mulKmallocFlagKernel);

/*
extern inline void *mul_kmalloc(void *UNUSED_ARG(pd), size_t sz);

extern inline void mul_kfree(void *UNUSED_ARG(pd), void *ptr);

#ifdef MUL_SUPPORT_XTRA_MALLOC

extern inline void *mul_kcalloc(void *UNUSED_ARG(pd), size_t num, size_t sz);

extern inline void *mul_krealloc(
		void *UNUSED_ARG(pd), void *ptr, size_t oldSz, size_t newSz);

#endif
*/
