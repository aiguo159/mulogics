#include <stdio.h>

#include "mul/base/malloc_fn.h"

int fn(void)
{
	int *p1 = (int*)STD_MALLOC(sizeof(int));
	*p1 = 10;
	printf("@%p: %d\n", p1, *p1);

	STD_FREE(p1);

	p1 = STD_MALLOC_T(int, sizeof(int));
	*p1 = 10;
	STD_FREE(p1);

	p1 = (int*)MUL_MALLOC(sizeof(int));
	*p1 = 10;
	MUL_FREE(p1);

	p1 = MUL_MALLOC_T(int, sizeof(int));
	*p1 = 10;
	MUL_FREE(p1);

	return 0;
}

int main(void)
{
	fn();
	return 0;
}
