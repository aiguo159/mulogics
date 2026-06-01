#include <stdio.h>

#include "mul/base/occasional.h"

int main(void)
{
	int i;

	for (i = 0; i < 20; ++i) {
		MUL_DO_ONCE(printf("do-once: i=%d\n", i));
	}
	for (i = 0; i < 20; ++i) {
		MUL_DO_EVERY_N(5, printf("every-5: i=%d\n", i));
	}

	for (i = 0; i < 20; ++i) {
		MUL_DO_FIRST_N(3, printf("first-3: i=%d\n", i));
	}

	for (i = 0; i < 13; ++i) {
		MUL_DO_AFTER_N(10, printf("after-10: i=%d\n", i));
	}

	// Doesn't work:
	/*for (i = 0; i < 100; ++i) {
		MUL_DO_EVERY_N(10,
				MUL_DO_FIRST_N(3, printf("first-3-of-every-10: i=%d\n", i)));
	}*/

	return 0;
}
