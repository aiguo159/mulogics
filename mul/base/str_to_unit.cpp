/*
@file str_to_unit.cpp

*/

#include "mul/base/str_to.hpp"
#include "mul/base/unit.h"

TEST_FN(str_to, all, eMulUtContinueOnFail, {
	const char s0[] = "3478";
	unsigned int len = sizeof(s0) - 1;
	long n;
	TEST_EQ(true, mul::str_to(s0, len, n));
	TEST_EQ(3478, n);

	unsigned long na;
	TEST_EQ(true, mul::str_to(s0, len, na));
	TEST_EQ(3478, na);

	long long nb;
	TEST_EQ(true, mul::str_to(s0, len, nb));
	TEST_EQ(3478, nb);

	unsigned long long nc;
	TEST_EQ(true, mul::str_to(s0, len, nc));
	TEST_EQ(3478, nc);

	const char s1[] = "abcd";
	len = sizeof(s1) - 1;
	TEST_EQ(false, mul::str_to(s1, len, n));

	const char s2[] = "3.7";
	len = sizeof(s2) - 1;
	TEST_EQ(false, mul::str_to(s2, len, n));

	float f0;
	TEST_EQ(true, mul::str_to(s2, len, f0));
	TEST_EQ(true, ((f0 >= 3.6999) && (f0 <= 3.7001)));
	double d0;
	TEST_EQ(true, mul::str_to(s2, len, d0));
	TEST_EQ(true, ((d0 >= 3.6999999) && (d0 <= 3.7000001)));
	long double ld0;
	TEST_EQ(true, mul::str_to(s2, len, ld0));
	TEST_EQ(true, ((ld0 >= 3.6999999) && (ld0 <= 3.7000001)));
})
