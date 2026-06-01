/*
@file range2os_unit.cpp

*/

#include "mul/base/range2os.hpp"

#include <array>
#include <forward_list>
#include <sstream>
#include <vector>

#include "mul/base/unit.h"

namespace {

static constexpr const char *kNames4[] = {"a", "b", "c", "d"};
static constexpr const char *kNames3[] = {"x", "y", "z"};

}

TEST_FN(Range2Os, rng2json, eMulUtContinueOnFail, {
	std::array<int, 3> rng{1, 2, 3};
	std::ostringstream os;
	mul::sio::rng2json(os, rng, kNames3);
	TEST_STR_EQ("{\"x\":1,\"y\":2,\"z\":3}", os.str().c_str());

	std::array<int, 0> empty{};
	std::ostringstream osEmpty;
	mul::sio::rng2json(osEmpty, empty, kNames3);
	TEST_STR_EQ("{}", osEmpty.str().c_str());
})

TEST_FN(Range2Os, rng2json_indented, eMulUtContinueOnFail, {
	std::array<int, 2> rng{7, 9};
	static constexpr const char *names[] = {"x", "y"};
	std::ostringstream os;
	const char *firstInd = "";
	const char *subInd = "  ";
	mul::sio::rng2json(os, rng, names, firstInd, subInd);
	TEST_STR_EQ("{\n  \"x\":7,\n  \"y\":9\n}\n", os.str().c_str());

	std::array<int, 0> empty{};
	std::ostringstream osEmpty;
	mul::sio::rng2json(osEmpty, empty, names, firstInd, subInd);
	TEST_STR_EQ("{}\n", osEmpty.str().c_str());
})

TEST_FN(Range2Os, rng2csv, eMulUtContinueOnFail, {
	std::vector<int> rng{4, 5, 6};
	std::ostringstream os;
	mul::sio::rng2csv(os, rng);
	TEST_STR_EQ("4,5,6", os.str().c_str());

	std::vector<int> empty;
	std::ostringstream osEmpty;
	mul::sio::rng2csv(osEmpty, empty);
	TEST_STR_EQ("", osEmpty.str().c_str());

	std::forward_list<int> fl{4, 5, 6};
	std::ostringstream osFl;
	mul::sio::rng2csv(osFl, fl);
	TEST_STR_EQ("4,5,6", osFl.str().c_str());
})

TEST_FN(Range2Os, rng_kv, eMulUtContinueOnFail, {
	std::array<int, 3> rng{8, 0, 3};
	std::ostringstream osSep;
	mul::sio::rng_kv_separated(osSep, rng, kNames3);
	TEST_STR_EQ("x: 8, y: 0, z: 3", osSep.str().c_str());

	std::ostringstream osLines;
	mul::sio::rng_kv_lines(osLines, rng, kNames3);
	TEST_STR_EQ("x:8\ny:0\nz:3\n", osLines.str().c_str());

	std::ostringstream osLines2;
	mul::sio::rng_kv_lines2(osLines2, rng, kNames3, "  ", ':');
	TEST_STR_EQ("  x:8\n  y:0\n  z:3\n", osLines2.str().c_str());

	std::array<int, 0> empty{};
	std::ostringstream osSepEmpty;
	mul::sio::rng_kv_separated(osSepEmpty, empty, kNames3);
	TEST_STR_EQ("", osSepEmpty.str().c_str());

	std::ostringstream osLinesEmpty;
	mul::sio::rng_kv_lines(osLinesEmpty, empty, kNames3);
	TEST_STR_EQ("", osLinesEmpty.str().c_str());

	std::ostringstream osLines2Empty;
	mul::sio::rng_kv_lines2(osLines2Empty, empty, kNames3, "  ", ':');
	TEST_STR_EQ("", osLines2Empty.str().c_str());
})

TEST_FN(Range2Os, single_element_boundaries, eMulUtContinueOnFail, {
	std::array<int, 1> one{42};
	static constexpr const char *kName1[] = {"k"};

	std::ostringstream osJson;
	mul::sio::rng2json(osJson, one, kName1);
	TEST_STR_EQ("{\"k\":42}", osJson.str().c_str());

	std::ostringstream osCsv;
	mul::sio::rng2csv(osCsv, one);
	TEST_STR_EQ("42", osCsv.str().c_str());

	std::ostringstream osKvSep;
	mul::sio::rng_kv_separated(osKvSep, one, kName1);
	TEST_STR_EQ("k: 42", osKvSep.str().c_str());

	std::ostringstream osKvLines;
	mul::sio::rng_kv_lines(osKvLines, one, kName1);
	TEST_STR_EQ("k:42\n", osKvLines.str().c_str());

	std::ostringstream osKvLines2;
	mul::sio::rng_kv_lines2(osKvLines2, one, kName1, "  ", ':');
	TEST_STR_EQ("  k:42\n", osKvLines2.str().c_str());

	std::ostringstream osNo0;
	mul::sio::rng2json_no0(osNo0, one, kName1);
	TEST_STR_EQ("{\"k\":42}", osNo0.str().c_str());
})

TEST_FN(Range2Os, rng2json_no0, eMulUtContinueOnFail, {
	std::array<int, 4> rng{0, 2, 0, 4};
	std::ostringstream os;
	mul::sio::rng2json_no0(os, rng, kNames4);
	TEST_STR_EQ("{\"b\":2,\"d\":4}", os.str().c_str());

	std::array<int, 4> allZero{0, 0, 0, 0};
	std::ostringstream osAllZero;
	mul::sio::rng2json_no0(osAllZero, allZero, kNames4);
	TEST_STR_EQ("{}", osAllZero.str().c_str());
})

TEST_FN(Range2Os, rng2json_no0_indented, eMulUtContinueOnFail, {
	std::array<int, 4> rng{0, 2, 0, 4};
	std::ostringstream os;
	const char *firstInd = "";
	const char *subInd = "  ";
	mul::sio::rng2json_no0(os, rng, kNames4, firstInd, subInd);
	TEST_STR_EQ("{\n  \"b\":2,\n  \"d\":4\n}\n", os.str().c_str());

	std::array<int, 4> allZero{0, 0, 0, 0};
	std::ostringstream osAllZero;
	mul::sio::rng2json_no0(osAllZero, allZero, kNames4, firstInd, subInd);
	TEST_STR_EQ("{\n}\n", osAllZero.str().c_str());
})

TEST_FN(Range2Os, input_rng_json_and_kv, eMulUtContinueOnFail, {
	std::forward_list<int> rng{1, 2, 3};
	std::ostringstream osJson;
	mul::sio::rng2json(osJson, rng, kNames3);
	TEST_STR_EQ("{\"x\":1,\"y\":2,\"z\":3}", osJson.str().c_str());

	std::ostringstream osJsonInd;
	const char *firstInd = "";
	const char *subInd = "  ";
	mul::sio::rng2json(osJsonInd, rng, kNames3, firstInd, subInd);
	TEST_STR_EQ("{\n  \"x\":1,\n  \"y\":2,\n  \"z\":3\n}\n",
			osJsonInd.str().c_str());

	std::ostringstream osKv;
	mul::sio::rng_kv_separated(osKv, rng, kNames3);
	TEST_STR_EQ("x: 1, y: 2, z: 3", osKv.str().c_str());
})

TEST_FN(Range2Os, input_rng_no0_json, eMulUtContinueOnFail, {
	std::forward_list<int> rng{0, 2, 0, 4};
	std::ostringstream os;
	mul::sio::rng2json_no0(os, rng, kNames4);
	TEST_STR_EQ("{\"b\":2,\"d\":4}", os.str().c_str());

	std::forward_list<int> allZero{0, 0, 0, 0};
	std::ostringstream osAllZero;
	mul::sio::rng2json_no0(osAllZero, allZero, kNames4);
	TEST_STR_EQ("{}", osAllZero.str().c_str());

	std::ostringstream osInd;
	const char *firstInd = "";
	const char *subInd = "  ";
	mul::sio::rng2json_no0(osInd, rng, kNames4, firstInd, subInd);
	TEST_STR_EQ("{\n  \"b\":2,\n  \"d\":4\n}\n", osInd.str().c_str());

	std::ostringstream osAllZeroInd;
	mul::sio::rng2json_no0(osAllZeroInd, allZero, kNames4, firstInd, subInd);
	TEST_STR_EQ("{\n}\n", osAllZeroInd.str().c_str());
})
