
#include "mul/linux/kernel/kpp_support.h"

#include <asm/atomic.h>
#include <linux/mutex.h>

#include "mul/linux/kernel/kmalloc.h"


void terminate(void)
{
	// @todo: kernel panic
	printk(KERN_ERR "terminate requested\n");
}

// C++ pure virtual function.
void __cxa_pure_virtual(void)
{
	printk(KERN_ERR "__cxa_pure_virtual() invoked\n");
}

// Global C++ class variable support
// {

#define ATEXIT_FNS_PER_BLK 20

typedef struct {
	void (*destructor_func)(void *);
	void *obj_ptr;
	void *dso_handle;
} AtexitFnEnt_t;

// We use a semi-circular linked-list to keep track of destructor functions:
// - nextBlk points to the next allocated block, and it is NULL on the last
//   block;
// - prevBlk points to the previous block, and it points to the last block
//   on the first block.
typedef struct _AtexitFnBlk {
	AtexitFnEnt_t atexitFnList[ATEXIT_FNS_PER_BLK];
	struct _AtexitFnBlk *prevBlk;
	struct _AtexitFnBlk *nextBlk;
	int useCnt;
} AtexitFnBlk_t;

void *__dso_handle = 0;

// The 1st block is statically allocated.
static AtexitFnBlk_t __firstAtexitFnBlk = {
	.prevBlk = &__firstAtexitFnBlk,
	.nextBlk = NULL,
	.useCnt = 0
};

static unsigned int  __atexitFnCntTot = 0;

int __cxa_atexit(void (*f)(void *), void *objptr, void *dso)
{
	AtexitFnBlk_t *px = __firstAtexitFnBlk.prevBlk;

	if (px->useCnt >= ATEXIT_FNS_PER_BLK) {
		AtexitFnBlk_t *p2 =
				(AtexitFnBlk_t*)kmalloc(sizeof(AtexitFnBlk_t), GFP_KERNEL);
		if (!p2) { return -1; }

		p2->prevBlk = px;
		p2->nextBlk = NULL;
		p2->useCnt = 0;
		__firstAtexitFnBlk.prevBlk = p2;
		px = p2;
	}

	px->atexitFnList[px->useCnt].destructor_func = f;
	px->atexitFnList[px->useCnt].obj_ptr = objptr;
	px->atexitFnList[px->useCnt].dso_handle = dso;

	++px->useCnt;
	++__atexitFnCntTot;
	return 0;
}

void __cxa_finalize(void *f)
{
	DBG_ONLY(printk(KERN_INFO "%s: %p\n", __func__, f);)
	if (!f) { // Run all destructor functions.
		AtexitFnBlk_t *px = __firstAtexitFnBlk.prevBlk;
		do {
			for (int i = px->useCnt - 1; i >= 0; --i) {
				if (px->atexitFnList[i].destructor_func) {
					(*(px->atexitFnList[i].destructor_func))(
							px->atexitFnList[i].obj_ptr);
				}
			}
			if (px == &__firstAtexitFnBlk) {
				px->prevBlk = px;
				px->nextBlk = NULL;
				px->useCnt = 0;
				__atexitFnCntTot = 0;
				break;
			} else {
				AtexitFnBlk_t *p2 = px->prevBlk;
				kfree(px);
				px = p2;
			}
		} while (1);
	} else {
		AtexitFnBlk_t *px = &__firstAtexitFnBlk;
		do {
			for (int i = 0; i < px->useCnt; ++i) {
				if (f == px->atexitFnList[i].destructor_func) {
					(*(px->atexitFnList[i].destructor_func))(
							px->atexitFnList[i].obj_ptr);
					px->atexitFnList[i].destructor_func = NULL;
				}
			}
			px = px->nextBlk;
		} while (px);
	}
}

// }
// Global C++ class variable support

// local static variable support
// {

#if defined(__arm__)
// ARM C++ ABI mandates that guard variables are 32-bit aligned, 32-bit values.
typedef union {
  //std::atomic_int
  atomic_t state;
  int32_t aligner;
} _Guard_t;
#else
// x86 C++ ABI (used by all other architectures) mandates that
// guard variables are 64-bit aligned, 64-bit values.
typedef union {
  //std::atomic_int
  atomic_t state;
  int64_t aligner;
} _Guard_t;
#endif

// From https://android.googlesource.com/platform/bionic/+/c9a659c/libc/bionic/__cxa_guard.cpp:
// Arm requires ((*gv & 1) == 1) after __cxa_guard_release, ((*gv & 3) == 0)
// after __cxa_guard_abort. X86 requires first byte not modified by
// __cxa_guard_acquire, first byte is non-zero after __cxa_guard_release.

// Initial value of the guard.
#define STATIC_INIT_NOT_STARTED    0
#define STATIC_INIT_COMPLETE       1
#define STATIC_INIT_UNDERWAY   0x100

DEFINE_MUTEX(_cxa_guard_mtx);

// Returns 1 if caller needs to initialize the guarded object, 0 otherwise.
int __cxa_guard_acquire(_Guard_t *g)
{
	if (atomic_read(&g->state) == STATIC_INIT_COMPLETE) { return 0; }

	mutex_lock(&_cxa_guard_mtx);
	if (atomic_read(&g->state) == STATIC_INIT_COMPLETE) {
		// init was done while waiting for lock.
		mutex_unlock(&_cxa_guard_mtx);
		return 0;
	}
	atomic_set(&g->state, STATIC_INIT_UNDERWAY);
	return 1;
}

void __cxa_guard_release(_Guard_t *g)
{
	atomic_set(&g->state, STATIC_INIT_COMPLETE);
	mutex_unlock(&_cxa_guard_mtx);
}

void __cxa_guard_abort(_Guard_t* g)
{
  mutex_unlock(&_cxa_guard_mtx);
  // Reset so init may be tried again.
  atomic_set(&g->state, STATIC_INIT_NOT_STARTED);
}

// }
// local static variable support

// Use a run-time changeable allocator for C++ -- so we could change it as
// needed, e.g., use an allocator with memory accounting.
GLOBAL_VAR mulMemAllocator_t *_g_mulKnlCppMemAllocator =
		&g_mulStdMemAllocator;

mulMemAllocator_t *mul_kpp_set_mem_allocator(mulMemAllocator_t *ma)
{
	if (ma) {
		mulMemAllocator_t *old = _g_mulKnlCppMemAllocator;
		_g_mulKnlCppMemAllocator = ma;
		return old;
	} else {
		return _g_mulKnlCppMemAllocator;
	}
}

void *mul_kpp_alloc(size_t sz)
{
	return OOC_MALLOC(_g_mulKnlCppMemAllocator, sz);
}

void mul_kpp_free(void *p)
{
	OOC_FREE(_g_mulKnlCppMemAllocator, p);
}

void *mul_kalloc_usr(size_t sz)
{
	return kmalloc(sz, GFP_USER);
}

void mul_kfree_usr(void *p)
{
	kfree(p);
}

#ifdef MUL_SUPPORT_XTRA_MALLOC

void *mul_kpp_calloc(size_t num, size_t sz);
{
	return OOC_CALLOC(_g_mulKnlCppMemAllocator, num, sz);
}

void *mul_kpp_realloc(void *ptr, size_t oldSz, size_t newSz)
{
	return OOC_REALLOC(_g_mulKnlCppMemAllocator, ptr, oldSz, newSz);
}

void *mul_kcalloc_usr(size_t num, size_t sz)
{
	return kmalloc(sz * num, GFP_USER);
}

void *mul_krealloc_usr(void *ptr, size_t oldSz, size_t newSz)
{
	void *buf = kmalloc(newSz, GFP_USER);
	if (buf && ptr && (buf != ptr)) {
		memcpy(buf, ptr, GFP_USER);
		kfree(ptr);
	}

	return buf;
}

#endif

