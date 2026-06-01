/*
@file arr_utils_unit.cpp

*/

#include "mul/base/arr_utils.hpp"

#include <array>
#include <sstream>

#include "mul/base/unit.h"

namespace {

static_assert(mul::NoopRangeChk<int, 4>::in_range(-1));
static_assert(mul::NoopRangeChk<int, 4>::in_range(1024));

}

TEST_FN(ArrUtils, range_chk, eMulUtContinueOnFail, {
	mul::FullRangeChk<int, 4> fullChk;
	TEST_TRUE(fullChk.in_range(0));
	TEST_TRUE(fullChk.in_range(3));
	TEST_FALSE(fullChk.in_range(-1));
	TEST_FALSE(fullChk.in_range(4));

	mul::UpperRangeChk<int, 4> upperChk;
	TEST_TRUE(upperChk.in_range(0));
	TEST_TRUE(upperChk.in_range(3));
	TEST_FALSE(upperChk.in_range(-1));
	TEST_FALSE(upperChk.in_range(4));

	mul::UpperRangeChkRt<int> upperRtChk{4};
	TEST_TRUE(upperRtChk.in_range(0));
	TEST_TRUE(upperRtChk.in_range(3));
	TEST_FALSE(upperRtChk.in_range(-1));
	TEST_FALSE(upperRtChk.in_range(4));

	mul::FullRangeChkRt<int> fullRtChk{4};
	TEST_TRUE(fullRtChk.in_range(0));
	TEST_TRUE(fullRtChk.in_range(3));
	TEST_FALSE(fullRtChk.in_range(-1));
	TEST_FALSE(fullRtChk.in_range(4));
})
