/*
@file arr_cntrs_unit.cpp

*/

#include "mul/base/arr_cntrs.hpp"

#include <array>
#include <sstream>

#include "mul/base/range2os.hpp"
#include "mul/base/unit.h"

namespace {

struct ChkLt3 {
	static bool in_range(unsigned int idx) {
		return idx < 3;
	}
};

}  // namespace

TEST_FN(ArrCntrs, basics, eMulUtContinueOnFail, {
	static constexpr const char *arCntNames[] = {
			"init", "running", "stopping"
	};

	mul::ArrCntrs<std::atomic<uint64_t>, 3, const char*, arCntNames> ar3;
	for (unsigned int i = 0; i < 3; ++i) {
		TEST_EQ(0, ar3.val(i));
	}
	ar3.inc(0);
	TEST_EQ(1, ar3.val(0));
	TEST_EQ(0, ar3.val(1));
	TEST_EQ(0, ar3.val(2));

	ar3.inc(0);
	TEST_EQ(2, ar3.val(0));

	ar3.inc(1);
	TEST_EQ(1, ar3.val(1));

	ar3.dec(0);
	TEST_EQ(1, ar3.val(0));

	ar3.add(1, 5);
	TEST_EQ(6, ar3.val(1));

	ar3.sub(1, 2);
	TEST_EQ(4, ar3.val(1));

	ar3.set(2, 7);
	TEST_EQ(7, ar3.val(2));

	ar3[2].store(9);
	TEST_EQ(9, ar3.val(2));

	std::array<uint64_t, 3> v3;
	TEST_EQ(3, ar3.vals(v3));
	TEST_EQ(1, v3[0]);
	TEST_EQ(4, v3[1]);
	TEST_EQ(9, v3[2]);

	std::ostringstream os1;
	ar3.output(os1, mul::sio::rng2json_fn);
	TEST_EQ(std::string{"{\"init\":1,\"running\":4,\"stopping\":9}"}, os1.str());

	std::ostringstream os2;
	ar3.output(os2, mul::sio::rng2json_fn, "  ", "    ");
	TEST_EQ(std::string{"  {\n    \"init\":1,\n    \"running\":4,\n    \"stopping\":9\n  }\n"}, os2.str());

	std::array<uint64_t, 2> v2;
	TEST_EQ(2, ar3.vals(v2));
	TEST_EQ(1, v2[0]);
	TEST_EQ(4, v2[1]);

	ar3.clr();
	TEST_EQ(0, ar3.val(0));
	TEST_EQ(0, ar3.val(1));
	TEST_EQ(0, ar3.val(2));

	mul::DummyArrCntrs<std::atomic<uint64_t>, 3, const char*, arCntNames> ard;
	ard.inc(0);
	ard.inc(0);
	ard.inc(0);
	ard.inc(1);
	ard.add(1, 5);
	ard.sub(1, 2);
	ard.set(2, 7);
	ard[0].store(11);

	TEST_EQ(3, ard.vals(v3));
	TEST_EQ(0, v3[0]);
	TEST_EQ(0, v3[1]);
	TEST_EQ(0, v3[2]);
	std::ostringstream os3;
	ard.output(os3, mul::sio::rng2json_fn);
	TEST_EQ(std::string{"{\"init\":0,\"running\":0,\"stopping\":0}"}, os3.str());
})

TEST_FN(ArrCntrs, enIdx, eMulUtContinueOnFail, {
	static constexpr const char *arCntNames[] = {
			"init", "running", "stopping"
	};

	enum class ArIdx {
		init = 0,
		run,
		stop
	};

	mul::ArrCntrs<std::atomic<uint64_t>, 3, const char*, arCntNames, ArIdx> ar3;
	TEST_EQ(0, ar3.val(ArIdx::init));
	TEST_EQ(0, ar3.val(ArIdx::run));
	TEST_EQ(0, ar3.val(ArIdx::stop));

	ar3.inc(ArIdx::init);
	ar3.inc(ArIdx::init);
	ar3.inc(ArIdx::run);
	ar3.inc(ArIdx::run);
	ar3.dec(ArIdx::init);
	ar3.inc(ArIdx::init);
	ar3.add(ArIdx::stop, 5);

	TEST_EQ(2, ar3.val(ArIdx::init));
	TEST_EQ(2, ar3.val(ArIdx::run));
	TEST_EQ(5, ar3.val(ArIdx::stop));

	std::array<uint64_t, 3> v3;
	TEST_EQ(3, ar3.vals(v3));
	TEST_EQ(2, v3[0]);
	TEST_EQ(2, v3[1]);
	TEST_EQ(5, v3[2]);

	std::ostringstream os;
	ar3.output(os, mul::sio::rng2json_fn, "  ", "    ");
	TEST_EQ(std::string{"  {\n    \"init\":2,\n    \"running\":2,\n    \"stopping\":5\n  }\n"}, os.str());

})

TEST_FN(ArrCntrs, rangeChk, eMulUtContinueOnFail, {
	static constexpr const char *arCntNames[] = {
			"init", "running", "stopping"
	};

	mul::ArrCntrs<std::atomic<uint64_t>, 3, const char*, arCntNames,
			unsigned int, ChkLt3> ar3;

	ar3.inc(0);
	ar3.inc(9);
	TEST_EQ(1, ar3.val(0));
	TEST_EQ(0, ar3.val(9));
})
