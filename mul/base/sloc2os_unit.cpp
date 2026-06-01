/*
@file sloc2os_unit.cpp

Unit tests for sloc2os formatters.
*/

#include <iostream>
#include <regex>
#include <sstream>

#include "mul/base/sloc2os.hpp"
#include "mul/base/unit.h"

std::source_location get_src_loc(void*)
{
	static std::source_location loc = std::source_location::current();
	return loc;
}

TEST_FN(sloc2os, print, eMulUtContinueOnFail, {
	auto loc = get_src_loc(nullptr);
	{
		std::ostringstream ss1;
		ss1 << mul::SlocFileLine{loc};
		TEST_EQ(ss1.str(), std::string{"mul/base/sloc2os_unit.cpp#16"});
		std::cout << ss1.str() << "\n";

		std::ostringstream ss2;
		ss2 << mul::SlocFileLine<char, ':'>{loc};
		TEST_EQ(ss2.str(), std::string{"mul/base/sloc2os_unit.cpp:16"});
		std::cout << ss2.str() << "\n";
	}

	{
		// GCC uses "void*", Clang uses "void *" - use regex to match both
		std::ostringstream ss1;
		ss1 << mul::SlocFuncFile{loc};
		TEST_TRUE(std::regex_match(ss1.str(),
				std::regex(R"(std::source_location get_src_loc\(void\s?\*\)@mul/base/sloc2os_unit\.cpp)")));
		std::cout << ss1.str() << "\n";

		std::ostringstream ss2;
		ss2 << mul::SlocFuncFile<char, '#'>{loc};
		TEST_TRUE(std::regex_match(ss2.str(),
				std::regex(R"(std::source_location get_src_loc\(void\s?\*\)#mul/base/sloc2os_unit\.cpp)")));
		std::cout << ss2.str() << "\n";
	}

	{
		// GCC uses "void*", Clang uses "void *" - use regex to match both
		std::ostringstream ss1;
		ss1 << mul::SlocFuncFileLine{loc};
		TEST_TRUE(std::regex_match(ss1.str(),
				std::regex(R"(std::source_location get_src_loc\(void\s?\*\)@mul/base/sloc2os_unit\.cpp#16)")));
		std::cout << ss1.str() << "\n";

		std::ostringstream ss2;
		ss2 << mul::SlocFuncFileLine<char, ':', '$'>{loc};
		TEST_TRUE(std::regex_match(ss2.str(),
				std::regex(R"(std::source_location get_src_loc\(void\s?\*\):mul/base/sloc2os_unit\.cpp\$16)")));
		std::cout << ss2.str() << "\n";
	}

	{
		// Column numbers differ between GCC and Clang - use regex to match any column
		std::ostringstream ss1;
		ss1 << mul::SlocFileLineCol{loc};
		TEST_TRUE(std::regex_match(ss1.str(),
				std::regex(R"(mul/base/sloc2os_unit\.cpp#16:\d+)")));
		std::cout << ss1.str() << "\n";

		std::ostringstream ss2;
		ss2 << mul::SlocFileLineCol<char, ':', '$'>{loc};
		TEST_TRUE(std::regex_match(ss2.str(),
				std::regex(R"(mul/base/sloc2os_unit\.cpp:16\$\d+)")));
		std::cout << ss2.str() << "\n";
	}
})
