/*
@file kpp_rt.cpp

*/

//#include "mul/linux/kernel/kpp_support.h"
#include "mul/base/defs.h"
#include "mul/base/malloc_types.h"

extern "C" GLOBAL_VAR mulMemAllocator_t *_g_mulKnlCppMemAllocator;

void *operator new(size_t sz) throw ()
{
	return OOC_MALLOC(_g_mulKnlCppMemAllocator, sz);
}

void *operator new[](size_t sz) throw ()
{
	return OOC_MALLOC(_g_mulKnlCppMemAllocator, sz);
}

void operator delete(void *p)
{
	OOC_FREE(_g_mulKnlCppMemAllocator, p);
}

void operator delete[](void *p)
{
	OOC_FREE(_g_mulKnlCppMemAllocator, p);
}

// undefined symbol: _ZdlPvm
// https://zhuanlan.zhihu.com/p/42816743
// To support sized delete in C++14.
void operator delete(void *p, size_t sz)
{
	OOC_FREE(_g_mulKnlCppMemAllocator, p);
}

