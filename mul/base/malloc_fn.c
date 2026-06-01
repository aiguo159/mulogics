/*
malloc_fn.c

*/


#include "mul/base/malloc_fn.h"

#ifdef __KERNEL__
	#include "mul/linux/kernel/kmalloc.h"
#else
	#include "mul/base/_usp/malloc_cstd.h"
#endif

mulMemAllocator_t *_g_pDftMemAllocator = &g_mulStdMemAllocator;

