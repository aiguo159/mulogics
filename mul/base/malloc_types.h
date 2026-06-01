/**
@file malloc_types.h

@brief Type definitions for memory allocation/de-allocation.

@ingroup mulBase
*/

#ifndef MUL_BASE_MALLOC_TYPES_H_
#define MUL_BASE_MALLOC_TYPES_H_

#include "mul/base/defs.h"
#include "mul/base/xio.h"

/// C standard memory allocation function type.
typedef void*(stdMallocFn_t)(size_t);

/// C standard memory free function type.
typedef void(stdMfreeFn_t)(void*);

/// Object-oriented "extended" memory allocation function type which takes an
/// extra pointer pointing to extra data (context) needed by the function.
typedef void*(mulMallocFn_t)(void* pCtxt, size_t);

/// Extended memory free function type which takes an extra pointer
/// pointing to extra data needed by the function.
typedef void(mulMfreeFn_t)(void* pCtxt, void* ptr);

/// Aligned memory allocation function type.
/// @param pCtxt  Allocator context
/// @param size   Size in bytes
/// @param align  Required alignment (must be power of 2)
/// @return Aligned pointer, or NULL on failure
typedef void*(mulAlignedMallocFn_t)(void* pCtxt, size_t size, size_t align);

/// Aligned memory free function type.
/// For C11 aligned_alloc and POSIX posix_memalign, regular free() works.
/// For manual over-allocation, a special free is needed.
typedef void(mulAlignedFreeFn_t)(void* pCtxt, void* ptr);

#ifdef MUL_SUPPORT_XTRA_MALLOC
// We don't really need calloc() & realloc() ...
/// C standard reallocate memory function type.
typedef void*(stdReallocFn_t)(void*, size_t);

/// Extended memory allocation function type which takes an extra pointer
/// pointing to extra data needed by the function.
/// Allocates and zero-initializes the memory.
typedef void*(mulCallocFn_t)(void* pCtxt, size_t num, size_t sz);

/// C standard type of function to allocate and zero-initialize an array.
/// Allocates a 0-filled block of memory for an array of num elements, each of
/// which is of size sz.
typedef void*(stdCallocFn_t)(size_t num, size_t sz);

/// Extended reallocate memory function which takes an extra pointer
/// pointing to extra data needed by the function.
/// @param _oldSz: amount of data from old buffer to be copied into new one.
/// Note: this is different from standard realloc() with the added _oldSz.
typedef void*(
	mulReallocFn_t)(void* pCtxt, void* ptr, size_t oldSz, size_t newSz);
#endif

typedef struct {
	const char* psName;
	const char* psDesp;

	void* pCtxt;
	mulMallocFn_t* fn_malloc;
	mulMfreeFn_t* fn_free;

#ifdef MUL_SUPPORT_XTRA_MALLOC
	mulCallocFn_t* fn_calloc;
	mulReallocFn_t* fn_realloc;
#endif
} mulMemAllocator_t;

#ifdef MUL_SUPPORT_XTRA_MALLOC
#define MUL_MEM_ALLOCATOR_INIT_G(_name, _desp,  \
		_maCtxt, _malloc_fn, _free_fn,  _calloc_fn, _realloc_fn)  \
{  \
	.psName     = _name,  \
	.psDesp     = _desp,  \
	.pCtxt      = _maCtxt,  \
	.fn_malloc  = _malloc_fn,  \
	.fn_free    = _free_fn,  \
	.fn_calloc  = _calloc_fn, \
	.fn_realloc = _realloc_fn \
}
#else
#define MUL_MEM_ALLOCATOR_INIT_G(_name, _desp,  \
		_maCtxt, _malloc_fn, _free_fn)  \
{  \
	.psName     = _name,  \
	.psDesp     = _desp, \
	.pCtxt      = _maCtxt,  \
	.fn_malloc  = _malloc_fn,  \
	.fn_free    = _free_fn  \
}
#endif

#define MUL_MEM_ALLOCATOR_INIT (mulMemAllocator_t)MUL_MEM_ALLOCATOR_INIT_G

// OOC: Object-Oriented C

#define OOC_MALLOC(_pAllocator, _sz)  \
	(_pAllocator)->fn_malloc((_pAllocator)->pCtxt, _sz)

#define OOC_MALLOC_T(_type, _pAllocator, _sz)  \
	(_type*)((_pAllocator)->fn_malloc((_pAllocator)->pCtxt, _sz))

#define OOC_FREE(_pAllocator, ptr)  \
	(_pAllocator)->fn_free((_pAllocator)->pCtxt, ptr)

#ifdef MUL_SUPPORT_XTRA_MALLOC
#define OOC_CALLOC(_pAllocator, num, _sz)  \
	(_pAllocator)->fn_calloc((_pAllocator)->pCtxt, num, _sz)

#define OOC_REALLOC(_pAllocator, ptr, _oldSz, _newSz)  \
	(_pAllocator)->fn_realloc((_pAllocator)->pCtxt, ptr, _oldSz, _newSz)
#endif

/// Aligned memory allocator structure.
typedef struct {
	const char* psName;
	const char* psDesp;

	void* pCtxt;
	mulAlignedMallocFn_t* fn_aligned_malloc;
	mulAlignedFreeFn_t* fn_aligned_free;
} mulAlignedAllocator_t;

#define MUL_ALIGNED_ALLOCATOR_INIT_G(_name, _desp,  \
		_maCtxt, _aligned_malloc_fn, _aligned_free_fn)  \
{  \
	.psName            = _name,  \
	.psDesp            = _desp,  \
	.pCtxt             = _maCtxt,  \
	.fn_aligned_malloc = _aligned_malloc_fn,  \
	.fn_aligned_free   = _aligned_free_fn  \
}

#define MUL_ALIGNED_ALLOCATOR_INIT  \
	(mulAlignedAllocator_t)MUL_ALIGNED_ALLOCATOR_INIT_G

#define OOC_ALIGNED_MALLOC(_pAllocator, _sz, _align)  \
	(_pAllocator)->fn_aligned_malloc((_pAllocator)->pCtxt, _sz, _align)

#define OOC_ALIGNED_FREE(_pAllocator, ptr)  \
	(_pAllocator)->fn_aligned_free((_pAllocator)->pCtxt, ptr)

#endif // MUL_BASE_MALLOC_TYPES_H_
