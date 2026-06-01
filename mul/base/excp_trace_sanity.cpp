/*
@file excp_trace_sanity.cpp

Sanity tests for ExcpTrace - exception tracing with stack location tracking.
Tests both std::exception types and non-standard exception types.

*/

#include "mul/base/excp_trace.hpp"

#include <array>
#include <cassert>
#include <cstring>
#include <iostream>
#include <stdexcept>

// Test throwing std::exception types
int f1_std_exception(int ni)
{
	switch (ni) {
	case 0:
		return 0;  // no exception
	case 1:
		THROW_EXCP_TRACE(std::exception{});
		break;
	case 2:
		THROW_EXCP_TRACE(std::bad_alloc{});
		break;
	case 3:
		THROW_EXCP_TRACE(std::range_error{"88 is too big"});
		break;
	case 4:
		THROW_EXCP_TRACE(std::bad_cast{});
		break;
	case 5:
		THROW_EXCP_TRACE(std::out_of_range{"10 is out of [0,9)"});
		break;
	}
	return 0;
}

// Custom exception type not derived from std::exception
struct CustomError {
	int code;
	const char* msg;
};

// Test throwing non-std::exception types
int f1_nonstandard(int ni)
{
	switch (ni) {
	case 10:
		THROW_EXCP_TRACE(42);  // int exception
		break;
	case 11:
		THROW_EXCP_TRACE("raw C string error");  // const char*
		break;
	case 12:
		THROW_EXCP_TRACE(std::string{"std::string exception"});
		break;
	case 13:
		THROW_EXCP_TRACE(3.14159);  // double
		break;
	case 14:
		THROW_EXCP_TRACE((CustomError{42, "custom error"}));  // custom struct
		break;
	}
	return 0;
}

// Intermediate function that adds to the trace
int f2(int ni)
{
	try {
		if (ni < 10) {
			return f1_std_exception(ni);
		} else {
			return f1_nonstandard(ni);
		}
	} CATCH_RETHROW_EXCP_TRACE
}

// Another intermediate to build up the trace
int f3(int ni)
{
	try {
		return f2(ni);
	} CATCH_RETHROW_EXCP_TRACE
}

void test_basic_trace()
{
	std::cout << "=== test_basic_trace ===\n";
	try {
		f3(3);  // range_error
	} catch (mul::ExcpTrace& et) {
		assert(std::strstr(et.what(), "88 is too big") != nullptr);
		assert(et.size() >= 3);  // Should have at least 3 stack frames
		std::cout << "what(): " << et.what() << "\n";
		std::cout << "trace size: " << et.size() << "\n";
		et.trace(std::cout);
	}
	std::cout << "PASS\n\n";
}

void test_origin_accessors()
{
	std::cout << "=== test_origin_accessors ===\n";
	try {
		f3(5);  // out_of_range
	} catch (mul::ExcpTrace& et) {
		// Test origin()
		assert(et.origin() != nullptr);

		// Test originType()
		assert(et.originType() != nullptr);
		std::cout << "origin_type: " << et.originType()->name() << "\n";

		// Test originIs<>()
		assert(et.originIs<std::out_of_range>());
		assert(!et.originIs<std::range_error>());

		// Test originAs<>()
		const auto* oor = et.originAs<std::out_of_range>();
		(void)oor;
		assert(oor != nullptr);
		assert(std::strstr(oor->what(), "out of [0,9)") != nullptr);
	}
	std::cout << "PASS\n\n";
}

void test_formatTrace()
{
	std::cout << "=== test_format_trace ===\n";
	try {
		f3(3);
	} catch (mul::ExcpTrace& et) {
		std::string formatted = et.formatTrace();
		std::cout << formatted << "\n";
		assert(formatted.find("88 is too big") != std::string::npos);
		assert(formatted.find("Stack trace:") != std::string::npos);
		assert(formatted.find("f1_std_exception") != std::string::npos);
	}
	std::cout << "PASS\n\n";
}

void test_nonstandard_int()
{
	std::cout << "=== test_nonstandard_int ===\n";
	try {
		f3(10);  // int exception
	} catch (mul::ExcpTrace& et) {
		std::cout << "what(): " << et.what() << "\n";
		// Type captured via template constructor
		assert(et.originIs<int>());
		assert(et.originType() != nullptr);
	}
	std::cout << "PASS\n\n";
}

void test_nonstandard_cstring()
{
	std::cout << "=== test_nonstandard_cstring ===\n";
	try {
		f3(11);  // const char* exception
	} catch (mul::ExcpTrace& et) {
		std::cout << "what(): " << et.what() << "\n";
		// Type captured via template constructor
		assert(et.originIs<const char*>());
		assert(et.originType() != nullptr);
	}
	std::cout << "PASS\n\n";
}

void test_nonstandard_string()
{
	std::cout << "=== test_nonstandard_string ===\n";
	try {
		f3(12);  // std::string exception
	} catch (mul::ExcpTrace& et) {
		std::cout << "what(): " << et.what() << "\n";
		// Type captured via template constructor
		assert(et.originIs<std::string>());
		assert(et.originType() != nullptr);
	}
	std::cout << "PASS\n\n";
}

void test_nonstandard_double()
{
	std::cout << "=== test_nonstandard_double ===\n";
	try {
		f3(13);  // double exception
	} catch (mul::ExcpTrace& et) {
		std::cout << "what(): " << et.what() << "\n";
		// Type captured via template constructor
		assert(et.originIs<double>());
		assert(et.originType() != nullptr);
	}
	std::cout << "PASS\n\n";
}

void test_custom_struct()
{
	std::cout << "=== test_custom_struct ===\n";
	try {
		f3(14);  // CustomError struct
	} catch (mul::ExcpTrace& et) {
		std::cout << "what(): " << et.what() << "\n";
		std::cout << "origin_type: " << (et.originType() ? et.originType()->name() : "null") << "\n";
		// Template constructor should have captured the type
		assert(et.originType() != nullptr);
		assert(et.originIs<CustomError>());
		// what() should indicate type was captured (not "non-std::exception")
		assert(std::strstr(et.what(), "(non-std::exception type)") == nullptr);
	}
	std::cout << "PASS\n\n";
}

void test_make_excp_trace()
{
	std::cout << "=== test_make_excp_trace ===\n";
	try {
		throw std::logic_error{"test make_excp_trace"};
	} catch (...) {
		auto et = MAKE_EXCP_TRACE();
		std::cout << "what(): " << et.what() << "\n";
		assert(std::strstr(et.what(), "test make_excp_trace") != nullptr);
	}
	std::cout << "PASS\n\n";
}

int main(int argc, const char* argv[])
{
	int ni = 0;
	if (argc > 1) {
		sscanf(argv[1], "%d", &ni);
	}

	if (ni == 0) {
		// Run all tests
		test_basic_trace();
		test_origin_accessors();
		test_formatTrace();
		test_nonstandard_int();
		test_nonstandard_cstring();
		test_nonstandard_string();
		test_nonstandard_double();
		test_custom_struct();
		test_make_excp_trace();
		std::cout << "=== ALL TESTS PASSED ===\n";
	} else {
		// Interactive mode - throw specific exception
		try {
			f3(ni);
		} catch (mul::ExcpTrace& et) {
			std::cout << et.formatTrace() << "\n";
		}
	}

	return 0;
}
