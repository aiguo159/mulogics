/**
@file kpp_support.h

@ingroup mulLnxKnl

*/

#ifndef MUL_BASE__LINUX_KPP_SUPPORT_H_
#define MUL_BASE__LINUX_KPP_SUPPORT_H_

#include <linux/stddef.h>

#include "mul/base/malloc_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/// Calls destructor function f or all destructor functions if f is NULL.
/// Normally this is called in crtend.o (automatically).
/// However, if crtend.o is not linked (normally not) into the module,
/// call this directly (at the end of module exit function) to invoke
/// all destructor functions.
extern void __cxa_finalize(void *f);

/// Sets cpp memory allocator.
/// @return old allocator.
mulMemAllocator_t *mul_kpp_set_mem_allocator(mulMemAllocator_t *ma);

extern void *mul_kpp_alloc(size_t sz);

extern void mul_kpp_free(void *p);

extern void *mul_kalloc_usr(size_t sz);

extern void mul_kfree_usr(void *p);

#ifdef MUL_SUPPORT_XTRA_MALLOC

extern void *mul_kpp_calloc(size_t num, size_t sz);

extern void *mul_kpp_realloc(void *ptr, size_t newSz);

extern void *mul_kcalloc_usr(size_t num, size_t sz);

extern void *mul_krealloc_usr(void *ptr, size_t oldSz, size_t newSz);
#endif

#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE__LINUX_KPP_SUPPORT_H_
