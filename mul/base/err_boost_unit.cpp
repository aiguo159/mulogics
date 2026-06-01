/**
@file err_boost_unit.cpp

Unit tests for err_boost.hpp - BoostErrorDetails and related functions.

*/

#include <iostream>
#include <new>
#include <sstream>
#include <type_traits>
#include <unordered_set>

#include <boost/system/error_code.hpp>

#include "mul/base/alloc_observer.hpp"
#include "mul/base/err_boost.hpp"
#include "mul/base/unit.h"

using namespace mul;

template<typename T>
using TestBlkObsAlloc = ObservedAllocator<T, BlkUseCount<>>;

template<typename T>
struct ThrowingAlloc {
	using value_type = T;

	ThrowingAlloc() noexcept = default;

	template<typename U>
	ThrowingAlloc(const ThrowingAlloc<U>&) noexcept
	{}

	T* allocate(std::size_t) {
		throw std::bad_alloc{};
	}

	void deallocate(T*, std::size_t) noexcept {}
};

// ============================================================================
// BoostErrorDetails basic tests
// ============================================================================

TEST_FN(BoostErrorDetails, basic, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::no_such_file_or_directory,
		boost::system::generic_category()
	};

	BoostErrorDetails details{ec};

	TEST_STR_EQ(details.e_cat(), ec.category().name());
	TEST_EQ(details.category_id(), &ErrCategory<kBoostErrCat>::instance());
	TEST_EQ(details.native().value(),
			static_cast<int>(boost::system::errc::no_such_file_or_directory));

	// Message should be non-empty for error codes
	std::string msg = details.message(0);
	TEST_TRUE(msg.size() > 0);
	std::cout << "  boost error message: " << msg << std::endl;
})

TEST_FN(BoostErrorDetails, success_code, eMulUtContinueOnFail, {
	boost::system::error_code ec{};  // Success (0)

	BoostErrorDetails details{ec};

	TEST_EQ(details.native().value(), 0);
	TEST_FALSE(details.native());  // evaluates to false for success

	std::string msg = details.message(0);
	// Boost provides a message even for success codes
	TEST_TRUE(!msg.empty());  // Non-empty message from boost
})

TEST_FN(BoostErrorDetails, clone, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::permission_denied,
		boost::system::generic_category()
	};

	BoostErrorDetails original{ec};
	// Access message
	std::string originalMsg = original.message(0);

	ErrDetails* cloned = original.clone();
	TEST_TRUE(cloned != nullptr);
	TEST_TRUE(cloned != &original);

	TEST_STR_EQ(cloned->e_cat(), ec.category().name());
	TEST_STR_EQ(cloned->message(0).c_str(), originalMsg.c_str());

	// Clean up
	cloned->del_self();
})

TEST_FN(BoostErrorDetails, alloc_clone_and_factory, eMulUtContinueOnFail, {
	typename BlkUseCount<>::Cntr_t blkCnt{};
	BlkUseCount<> obs{&blkCnt};
	using DynaDetails_t = DynaBoostErrorDetails<TestBlkObsAlloc>;
	using ColoDetails_t = BoostErrorDetailsT<false, TestBlkObsAlloc>;
	boost::system::error_code ec{
		boost::system::errc::permission_denied,
		boost::system::generic_category()
	};

	ColoDetails_t original{std::allocator_arg, ec, obs};
	static_assert(std::is_same_v<decltype(original.clone()), DynaDetails_t*>);

	TEST_EQ(0, obs.cnt());
	auto* cloned = original.clone();
	TEST_TRUE(cloned != nullptr);
	TEST_EQ(cloned->native().value(), ec.value());
	TEST_EQ(1, obs.cnt());
	cloned->del_self();
	TEST_EQ(0, obs.cnt());

	Error err = mk_boost_error<TestBlkObsAlloc>(std::allocator_arg, ec, obs);
	TEST_TRUE(err.failed());
	TEST_EQ(1, obs.cnt());
	err.clr();
	TEST_EQ(0, obs.cnt());

	err = mk_boost_error<TestBlkObsAlloc>(std::allocator_arg, ec.value(),
			ec.category(), obs);
	TEST_TRUE(err.failed());
	TEST_EQ(1, obs.cnt());
	err.clr();
	TEST_EQ(0, obs.cnt());
})

// ============================================================================
// make_boost_error tests
// ============================================================================

TEST_FN(mk_boost_error, from_error_code, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::address_in_use,
		boost::system::generic_category()
	};

	Error err = mk_boost_error(ec);

	TEST_TRUE(err.failed());
	TEST_EQ(err.code(), static_cast<int>(boost::system::errc::address_in_use));
	TEST_STR_EQ(err.e_cat(), ec.category().name());
	TEST_TRUE(err.details() != nullptr);

	std::cout << "  Error: " << err << std::endl;
})

TEST_FN(mk_boost_error, from_value_and_category, eMulUtContinueOnFail, {
	Error err = mk_boost_error(
		static_cast<int>(boost::system::errc::connection_refused),
		boost::system::generic_category()
	);

	TEST_TRUE(err.failed());
	TEST_EQ(err.code(),
			static_cast<int>(boost::system::errc::connection_refused));
	TEST_STR_EQ(err.e_cat(), boost::system::generic_category().name());
})

TEST_FN(mk_boost_error, success_returns_no_error, eMulUtContinueOnFail, {
	boost::system::error_code ec{};  // Success

	Error err = mk_boost_error(ec);

	TEST_FALSE(err.failed());
	TEST_EQ(err.code(), 0);
	TEST_EQ(err.details(), nullptr);
})

TEST_FN(mk_boost_error, zero_value_returns_no_error, eMulUtContinueOnFail, {
	Error err = mk_boost_error(0, boost::system::generic_category());

	TEST_FALSE(err.failed());
	TEST_EQ(err.code(), 0);
})

TEST_FN(mk_boost_error, alloc_failure_degrades_to_code_only,
		eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::permission_denied,
		boost::system::generic_category()
	};

	Error err = mk_boost_error<ThrowingAlloc>(std::allocator_arg, ec);

	TEST_TRUE(err.failed());
	TEST_EQ(err.code(), ec.value());
	TEST_TRUE(err.details() == nullptr);
	TEST_FALSE(is_boost_error(err));
	TEST_TRUE(get_boost_error_code(err) == nullptr);
})

// ============================================================================
// ColoBoostError tests
// ============================================================================

TEST_FN(ColoBoostError, basic, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::timed_out,
		boost::system::generic_category()
	};

	ColoBoostError err = mk_colo_boost_error(ec);

	TEST_TRUE(err.failed());
	TEST_EQ(err.code(), static_cast<int>(boost::system::errc::timed_out));
	TEST_STR_EQ(err.e_cat(), ec.category().name());

	// Access native error code through details
	TEST_EQ(err.details().native().value(),
			static_cast<int>(boost::system::errc::timed_out));

	std::cout << "  ColoBoostError: " << err << std::endl;
})

TEST_FN(ColoBoostError, copy, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::broken_pipe,
		boost::system::generic_category()
	};

	ColoBoostError err1 = mk_colo_boost_error(ec);
	ColoBoostError err2 = err1;  // Copy

	TEST_EQ(err1.code(), err2.code());
	TEST_STR_EQ(err1.e_cat(), err2.e_cat());
	TEST_EQ(err1.details().native().value(), err2.details().native().value());
})

TEST_FN(ColoBoostError, move, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::network_unreachable,
		boost::system::generic_category()
	};

	ColoBoostError err1 = mk_colo_boost_error(ec);
	int originalCode = err1.code();

	ColoBoostError err2 = std::move(err1);

	TEST_EQ(err2.code(), originalCode);
	TEST_TRUE(err2.failed());
})

TEST_FN(ColoBoostError, copy_to_error, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::invalid_argument,
		boost::system::generic_category()
	};

	ColoBoostError colo = mk_colo_boost_error(ec);
	Error err;
	colo.copy_to(&err);

	TEST_EQ(err.code(), colo.code());
	TEST_STR_EQ(err.e_cat(), colo.e_cat());
	TEST_TRUE(err.details() != nullptr);
})

// ============================================================================
// is_boost_error tests
// ============================================================================

TEST_FN(is_boost_error, identifies_boost_errors, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::resource_unavailable_try_again,
		boost::system::generic_category()
	};

	Error boostErr = mk_boost_error(ec);
	TEST_TRUE(is_boost_error(boostErr));

	// Non-boost error
	Error otherErr{42, nullptr};
	TEST_FALSE(is_boost_error(otherErr));

	// No-error
	Error noErr;
	TEST_FALSE(is_boost_error(noErr));
})

TEST_FN(is_boost_error, with_specific_code, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::operation_canceled,
		boost::system::generic_category()
	};

	Error err = mk_boost_error(ec);

	TEST_TRUE(is_boost_error(err, ec));

	// Different error code
	boost::system::error_code ec2{
		boost::system::errc::operation_in_progress,
		boost::system::generic_category()
	};
	TEST_FALSE(is_boost_error(err, ec2));
})

TEST_FN(is_boost_errc, with_boost_errc, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::permission_denied,
		boost::system::generic_category()
	};
	Error err = mk_boost_error(ec);

	TEST_TRUE(is_boost_errc(err, boost::system::errc::permission_denied));
	TEST_FALSE(is_boost_errc(
			err, boost::system::errc::no_such_file_or_directory));
})

TEST_FN(get_boost_error_code, returns_native, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::function_not_supported,
		boost::system::generic_category()
	};

	Error err = mk_boost_error(ec);

	const boost::system::error_code* native = get_boost_error_code(err);
	TEST_TRUE(native != nullptr);
	TEST_EQ(native->value(), ec.value());
	TEST_TRUE(native->category() == ec.category());

	// Non-boost error returns nullptr
	Error otherErr{42, nullptr};
	TEST_EQ(get_boost_error_code(otherErr), nullptr);
})

// ============================================================================
// Error comparison tests
// ============================================================================

TEST_FN(BoostError, equality, eMulUtContinueOnFail, {
	boost::system::error_code ec1{
		boost::system::errc::bad_address,
		boost::system::generic_category()
	};
	boost::system::error_code ec2{
		boost::system::errc::bad_address,
		boost::system::generic_category()
	};
	boost::system::error_code ec3{
		boost::system::errc::bad_message,
		boost::system::generic_category()
	};

	Error err1 = mk_boost_error(ec1);
	Error err2 = mk_boost_error(ec2);
	Error err3 = mk_boost_error(ec3);

	// Same error code and category
	TEST_TRUE(err1 == err2);

	// Different error code
	TEST_FALSE(err1 == err3);
})

TEST_FN(BoostError, ordering, eMulUtContinueOnFail, {
	boost::system::error_code ec1{1, boost::system::generic_category()};
	boost::system::error_code ec2{2, boost::system::generic_category()};

	Error err1 = mk_boost_error(ec1);
	Error err2 = mk_boost_error(ec2);

	TEST_TRUE((err1 <=> err2) < 0);
	TEST_TRUE((err2 <=> err1) > 0);
	TEST_TRUE((err1 <=> err1) == 0);
})

TEST_FN(BoostError, hash, eMulUtContinueOnFail, {
	boost::system::error_code ec1{
		boost::system::errc::io_error,
		boost::system::generic_category()
	};
	boost::system::error_code ec2{
		boost::system::errc::io_error,
		boost::system::generic_category()
	};
	boost::system::error_code ec3{
		boost::system::errc::is_a_directory,
		boost::system::generic_category()
	};

	Error err1 = mk_boost_error(ec1);
	Error err2 = mk_boost_error(ec2);
	Error err3 = mk_boost_error(ec3);

	std::size_t h1 = std::hash<Error>{}(err1);
	std::size_t h2 = std::hash<Error>{}(err2);
	std::size_t h3 = std::hash<Error>{}(err3);

	// Same errors should have same hash
	TEST_EQ(h1, h2);

	// Different errors should (likely) have different hash
	TEST_NE(h1, h3);

	// Should work in unordered_set
	std::unordered_set<Error> errSet;
	errSet.insert(err1);
	errSet.insert(err3);
	TEST_EQ(errSet.size(), 2u);
})

// ============================================================================
// Error output tests
// ============================================================================

TEST_FN(BoostError, ostream, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::no_such_file_or_directory,
		boost::system::generic_category()
	};

	Error err = mk_boost_error(ec);

	std::ostringstream oss;
	oss << err;

	std::string output = oss.str();
	TEST_TRUE(output.size() > 0);
	std::cout << "  ostream output: " << output << std::endl;

	// Should contain the error code
	TEST_TRUE(output.find(std::to_string(err.code())) != std::string::npos);
})

// ============================================================================
// System category tests
// ============================================================================

TEST_FN(BoostError, system_category, eMulUtContinueOnFail, {
	// Test with system category (OS-specific errors)
	boost::system::error_code ec{ENOENT, boost::system::system_category()};

	Error err = mk_boost_error(ec);

	TEST_TRUE(err.failed());
	TEST_EQ(err.code(), ENOENT);

	std::cout << "  System category error: " << err << std::endl;
})

// ============================================================================
// ColoBoostError comparison tests
// ============================================================================

TEST_FN(ColoBoostError, equality, eMulUtContinueOnFail, {
	boost::system::error_code ec1{
		boost::system::errc::already_connected,
		boost::system::generic_category()
	};
	boost::system::error_code ec2{
		boost::system::errc::already_connected,
		boost::system::generic_category()
	};

	ColoBoostError err1 = mk_colo_boost_error(ec1);
	ColoBoostError err2 = mk_colo_boost_error(ec2);

	TEST_TRUE(err1 == err2);
})

TEST_FN(ColoBoostError, hash, eMulUtContinueOnFail, {
	boost::system::error_code ec{
		boost::system::errc::not_connected,
		boost::system::generic_category()
	};

	ColoBoostError err = mk_colo_boost_error(ec);

	std::size_t h = std::hash<ColoBoostError>{}(err);
	TEST_TRUE(h != 0);  // Just verify it compiles and runs

	std::unordered_set<ColoBoostError> errSet;
	errSet.insert(err);
	TEST_EQ(errSet.size(), 1u);
})
