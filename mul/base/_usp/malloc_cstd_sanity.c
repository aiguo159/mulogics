#include <stdio.h>
#include <stdint.h>

#include "mul/base/_usp/malloc_cstd.h"

int fn(void)
{
	int *p1 = OOC_MALLOC_T(int, &g_mulStdMemAllocator, sizeof(int));
	*p1 = 10;

#ifdef MUL_SUPPORT_XTRA_MALLOC
	int *p2 = MUL_REALLOC(int,
			&g_mulStdMemAllocator, p1, sizeof(int), 3 * sizeof(int));
	OOC_FREE(&g_mulStdMemAllocator, p2);

	int *p3 = MUL_CALLOC(int, &g_mulStdMemAllocator, 8, sizeof(int));
	OOC_FREE(&g_mulStdMemAllocator, p3);

	OOC_FREE(&g_mulStdMemAllocator, p2);
	OOC_FREE(&g_mulStdMemAllocator, p3);
#endif

	OOC_FREE(&g_mulStdMemAllocator, p1);

	printf("mem allocator: %s (%s)\n", g_mulStdMemAllocator.psName,
			g_mulStdMemAllocator.psDesp);

	// Test aligned allocation
	void *a16 = OOC_ALIGNED_MALLOC(&g_mulStdAlignedAllocator, 100, 16);
	if (a16) {
		if (((uintptr_t)a16 & 15) != 0) {
			printf("ERROR: 16-byte alignment failed\n");
			return 1;
		}
		printf("16-byte aligned alloc OK: %p\n", a16);
		OOC_ALIGNED_FREE(&g_mulStdAlignedAllocator, a16);
	} else {
		printf("ERROR: aligned malloc failed\n");
		return 1;
	}

	void *a64 = OOC_ALIGNED_MALLOC(&g_mulStdAlignedAllocator, 256, 64);
	if (a64) {
		if (((uintptr_t)a64 & 63) != 0) {
			printf("ERROR: 64-byte alignment failed\n");
			return 1;
		}
		printf("64-byte aligned alloc OK: %p\n", a64);
		OOC_ALIGNED_FREE(&g_mulStdAlignedAllocator, a64);
	} else {
		printf("ERROR: aligned malloc failed\n");
		return 1;
	}

	printf("aligned allocator: %s (%s)\n", g_mulStdAlignedAllocator.psName,
			g_mulStdAlignedAllocator.psDesp);

	return 0;
}

int main(void)
{
	return fn();
}
