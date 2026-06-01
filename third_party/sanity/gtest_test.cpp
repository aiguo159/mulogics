/*
@file gtest_test.cpp

*/

#include <string>

#include "gtest/gtest.h"

TEST(gtest, pass) {
	int nx = 1;
	EXPECT_EQ(1, nx);
}

/*TEST(gtest, fail) {
	int nx = 1;
	EXPECT_EQ(2, nx);
}
*/
