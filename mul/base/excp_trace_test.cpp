/**
@file excp_trace_test.cpp

Unit tests for ExcpTrace using Boost.ut.
Tests exception tracing with stack location tracking for both
std::exception types and non-standard exception types.

*/

#include "mul/base/excp_trace.hpp"

#include <boost/ut.hpp>

#include <cstring>
#include <stdexcept>
#include <string>

namespace {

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

// Custom exception with what() method (not derived from std::exception)
struct CustomWithWhat {
	std::string message;
	const char* what() const noexcept { return message.c_str(); }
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
	case 15:
		THROW_EXCP_TRACE((CustomWithWhat{"custom with what()"}));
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

}  // namespace

int main()
{
	using namespace boost::ut;

	"basic_trace"_test = [] {
		bool caught = false;
		try {
			f3(3);  // range_error
		} catch (mul::ExcpTrace& et) {
			caught = true;
			expect(std::strstr(et.what(), "88 is too big") != nullptr);
			expect(et.size() >= 3_ul) << "Should have at least 3 stack frames";
		}
		expect(caught) << "Exception should have been caught";
	};

	"origin_accessors"_test = [] {
		bool caught = false;
		try {
			f3(5);  // out_of_range
		} catch (mul::ExcpTrace& et) {
			caught = true;

			// Test origin()
			expect(et.origin() != nullptr);

			// Test originType()
			expect(et.originType() != nullptr);

			// Test originIs<>()
			expect(et.originIs<std::out_of_range>());
			expect(!et.originIs<std::range_error>());

			// Test originAs<>()
			const auto* oor = et.originAs<std::out_of_range>();
			expect(oor != nullptr);
			if (oor) {
				expect(std::strstr(oor->what(), "out of [0,9)") != nullptr);
			}
		}
		expect(caught);
	};

	"format_trace"_test = [] {
		bool caught = false;
		try {
			f3(3);
		} catch (mul::ExcpTrace& et) {
			caught = true;
			std::string formatted = et.formatTrace();
			expect(formatted.find("88 is too big") != std::string::npos);
			expect(formatted.find("Stack trace:") != std::string::npos);
			expect(formatted.find("f1_std_exception") != std::string::npos);
		}
		expect(caught);
	};

	"nonstandard_int"_test = [] {
		bool caught = false;
		try {
			f3(10);  // int exception
		} catch (mul::ExcpTrace& et) {
			caught = true;
			// Type should be captured via template constructor
			expect(et.originIs<int>());
			expect(et.originType() != nullptr);
			// what() shows type name (mangled), not the value
			expect(std::strstr(et.what(), "(non-std::exception type)") == nullptr);
		}
		expect(caught);
	};

	"nonstandard_cstring"_test = [] {
		bool caught = false;
		try {
			f3(11);  // const char* exception
		} catch (mul::ExcpTrace& et) {
			caught = true;
			// Type captured via template constructor
			expect(et.originIs<const char*>());
			expect(et.originType() != nullptr);
		}
		expect(caught);
	};

	"nonstandard_string"_test = [] {
		bool caught = false;
		try {
			f3(12);  // std::string exception
		} catch (mul::ExcpTrace& et) {
			caught = true;
			// Type captured via template constructor
			expect(et.originIs<std::string>());
			expect(et.originType() != nullptr);
		}
		expect(caught);
	};

	"nonstandard_double"_test = [] {
		bool caught = false;
		try {
			f3(13);  // double exception
		} catch (mul::ExcpTrace& et) {
			caught = true;
			// Type should be captured via template constructor
			expect(et.originIs<double>());
			expect(et.originType() != nullptr);
		}
		expect(caught);
	};

	"custom_struct"_test = [] {
		bool caught = false;
		try {
			f3(14);  // CustomError struct
		} catch (mul::ExcpTrace& et) {
			caught = true;
			// Template constructor should have captured the type
			expect(et.originType() != nullptr);
			expect(et.originIs<CustomError>());
			// what() should indicate type was captured (not "unknown")
			expect(std::strstr(et.what(), "(non-std::exception type)") == nullptr)
				<< "Type should be captured, not unknown";
		}
		expect(caught);
	};

	"custom_with_what"_test = [] {
		bool caught = false;
		try {
			f3(15);  // CustomWithWhat - has what() but not std::exception
		} catch (mul::ExcpTrace& et) {
			caught = true;
			// Template constructor should use what() directly
			expect(std::strstr(et.what(), "custom with what()") != nullptr)
				<< "what() should use CustomWithWhat::what()";
			expect(et.originIs<CustomWithWhat>());
		}
		expect(caught);
	};

	"make_excp_trace"_test = [] {
		bool caught = false;
		try {
			throw std::logic_error{"test make_excp_trace"};
		} catch (...) {
			caught = true;
			auto et = MAKE_EXCP_TRACE();
			expect(std::strstr(et.what(), "test make_excp_trace") != nullptr);
		}
		expect(caught);
	};

	"rethrow_origin"_test = [] {
		bool outerCaught = false;
		bool innerCaught = false;
		try {
			try {
				f3(5);  // out_of_range
			} catch (mul::ExcpTrace& et) {
				innerCaught = true;
				et.rethrowOrigin();  // Should rethrow the original
			}
		} catch (const std::out_of_range& e) {
			outerCaught = true;
			expect(std::strstr(e.what(), "out of [0,9)") != nullptr);
		}
		expect(innerCaught);
		expect(outerCaught) << "rethrowOrigin should throw std::out_of_range";
	};

	"no_exception_case"_test = [] {
		// Test that no exception is thrown when ni == 0
		expect(nothrow([] { f3(0); }));
	};

	"rethrow_null_origin"_test = [] {
		// ExcpTrace with null origin should throw logic_error on rethrowOrigin
		static constexpr auto loc = std::source_location::current();
		mul::ExcpTrace et{std::exception_ptr{}, &loc};
		expect(std::strstr(et.what(), "null exception_ptr") != nullptr);
		bool threwLogicError = false;
		try {
			et.rethrowOrigin();
		} catch (const std::logic_error& e) {
			threwLogicError = true;
			expect(std::strstr(e.what(), "null origin") != nullptr);
		}
		expect(threwLogicError) << "rethrowOrigin with null should throw logic_error";
	};

	"copy_semantics"_test = [] {
		bool caught = false;
		try {
			f3(3);  // range_error
		} catch (mul::ExcpTrace& et) {
			caught = true;
			// Test copy
			mul::ExcpTrace copy = et;
			expect(std::string{copy.what()} == std::string{et.what()});
			expect(copy.originType() == et.originType());
			expect(copy.size() == et.size());
			expect(copy.originIs<std::range_error>());
		}
		expect(caught);
	};

	"move_semantics"_test = [] {
		bool caught = false;
		try {
			f3(5);  // out_of_range
		} catch (mul::ExcpTrace& et) {
			caught = true;
			std::string origWhat = et.what();
			size_t origSize = et.size();
			// Test move
			mul::ExcpTrace moved = std::move(et);
			expect(std::string{moved.what()} == origWhat);
			expect(moved.size() == origSize);
			expect(moved.originIs<std::out_of_range>());
		}
		expect(caught);
	};

	return 0;
}
