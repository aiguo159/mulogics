/*
defs_test.cpp

*/

#include <cstdint>

#include "mul/base/defs.h"

#include "gtest/gtest.h"

struct TestSt {
	int a;
	int ALIGNED(8) b;
	void ALIGNED(16) *p;
};

PACKED(
	struct PkXyz {
		char x;
		char y;
		int z;
	}
);

TEST(defs, basics) {
	struct TestSt v;
	uint64_t nx = (uint64_t)&v.b;
	// 8-byte aligned.
	EXPECT_EQ(nx, (nx >> 3) << 3);
	nx = (uint64_t)&v.p;
	// 16-byte aligned.
	EXPECT_EQ(nx, (nx >> 4) << 4);
	v.p = NULL;

	GCC_ONLY(
		struct TestSt x;
		int *p = &x.b;
		EXPECT_EQ(&x, CONTAINER_OF(p, struct TestSt, b));
	)

	TYPE_OF(5) n = 10;
	TYPE_OF(n) m = 10;
	EXPECT_EQ(n, m);

	struct PkXyz tx;
	EXPECT_EQ(2 + sizeof(int), sizeof(tx));
}
