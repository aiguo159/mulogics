/*
@file err_stdec_unit.cpp

Unit tests for err_stdec.hpp (std::error_code wrapper)

*/

#include "mul/base/err_stdec.hpp"

#include <iostream>
#include <new>
#include <sstream>
#include <type_traits>
#include <unordered_set>

#include "mul/base/alloc_observer.hpp"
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
// StdEcDetails tests
// ============================================================================

TEST_FN(StdEcDetails, basic, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::no_such_file_or_directory);

	StdEcDetails details{ec};

	TEST_EQ(details.native().value(), ec.value());
	TEST_EQ(&details.native().category(), &ec.category());
	TEST_STR_EQ(details.e_cat(), ec.category().name());
	TEST_TRUE(details.category_id() != nullptr);

	std::string msg = details.message(0);
	std::cout << "  std error message: " << msg << std::endl;
	TEST_TRUE(msg.size() > 0);
})

TEST_FN(StdEcDetails, success_code, eMulUtContinueOnFail, {
	std::error_code ec{};  // Success (0)

	StdEcDetails details{ec};

	TEST_EQ(details.native().value(), 0);
	TEST_FALSE(details.native());  // evaluates to false for success

	std::string msg = details.message(0);
	// Std provides a message even for success codes
	TEST_TRUE(!msg.empty());  // Non-empty message from std
})

TEST_FN(StdEcDetails, clone, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::permission_denied);

	StdEcDetails original{ec};
	// Just create clone - no caching anymore
	(void)original.message(0);

	ErrDetails* cloned = original.clone();
	TEST_TRUE(cloned != nullptr);
	TEST_TRUE(cloned != &original);  // Different instance

	// Verify cloned has same error info
	auto* clonedStd = static_cast<DynaStdEcDetails<>*>(cloned);
	TEST_EQ(clonedStd->native().value(), ec.value());

	// Cleanup
	cloned->del_self();
})

TEST_FN(StdEcDetails, alloc_clone_and_factory, eMulUtContinueOnFail, {
	typename BlkUseCount<>::Cntr_t blkCnt{};
	BlkUseCount<> obs{&blkCnt};
	using DynaDetails_t = DynaStdEcDetails<TestBlkObsAlloc>;
	using ColoDetails_t = StdEcDetailsT<false, TestBlkObsAlloc>;
	std::error_code ec = std::make_error_code(std::errc::permission_denied);

	ColoDetails_t original{std::allocator_arg, ec, obs};
	static_assert(std::is_same_v<decltype(original.clone()), DynaDetails_t*>);

	TEST_EQ(0, obs.cnt());
	auto* cloned = original.clone();
	TEST_TRUE(cloned != nullptr);
	TEST_EQ(cloned->native().value(), ec.value());
	TEST_EQ(1, obs.cnt());
	cloned->del_self();
	TEST_EQ(0, obs.cnt());

	Error err = mk_stdec_error<TestBlkObsAlloc>(std::allocator_arg, ec, obs);
	TEST_TRUE(err.failed());
	TEST_EQ(1, obs.cnt());
	err.clr();
	TEST_EQ(0, obs.cnt());

	err = mk_stdec_error<TestBlkObsAlloc>(std::allocator_arg, ec.value(),
			ec.category(), obs);
	TEST_TRUE(err.failed());
	TEST_EQ(1, obs.cnt());
	err.clr();
	TEST_EQ(0, obs.cnt());
})

// ============================================================================
// mk_stdec_error tests
// ============================================================================

TEST_FN(mk_stdec_error, from_error_code, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::address_in_use);

	Error err = mk_stdec_error(ec);

	TEST_EQ(err.code(), ec.value());
	TEST_TRUE(err.failed());
	TEST_STR_EQ(err.e_cat(), ec.category().name());

	std::cout << "  Error: " << err.code() << ": " << err.message() << std::endl;
})

TEST_FN(mk_stdec_error, from_value_and_category, eMulUtContinueOnFail, {
	int ev = static_cast<int>(std::errc::connection_refused);

	Error err = mk_stdec_error(ev, std::generic_category());

	TEST_EQ(err.code(), ev);
	TEST_TRUE(err.failed());
	TEST_STR_EQ(err.e_cat(), std::generic_category().name());
})

TEST_FN(mk_stdec_error, success_returns_no_error, eMulUtContinueOnFail, {
	std::error_code ec{};  // Success

	Error err = mk_stdec_error(ec);

	TEST_FALSE(err.failed());
	TEST_EQ(err.code(), 0);
	TEST_TRUE(err.details() == nullptr);
})

TEST_FN(mk_stdec_error, zero_value_returns_no_error, eMulUtContinueOnFail, {
	Error err = mk_stdec_error(0, std::generic_category());

	TEST_FALSE(err.failed());
	TEST_EQ(err.code(), 0);
})

TEST_FN(mk_stdec_error, alloc_failure_degrades_to_code_only,
		eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::permission_denied);

	Error err = mk_stdec_error<ThrowingAlloc>(std::allocator_arg, ec);

	TEST_TRUE(err.failed());
	TEST_EQ(err.code(), ec.value());
	TEST_TRUE(err.details() == nullptr);
	TEST_FALSE(is_stdec_error(err));
	TEST_TRUE(get_stdec_error_code(err) == nullptr);
})

// ============================================================================
// ColoStdEcError tests
// ============================================================================

TEST_FN(ColoStdEcError, basic, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::timed_out);

	ColoStdEcError err = mk_colo_stdec_error(ec);

	TEST_EQ(err.code(), ec.value());
	TEST_TRUE(err.failed());
	TEST_STR_EQ(err.e_cat(), ec.category().name());

	std::cout << "  ColoStdEcError: " << err.code() << ": " << err.message() << std::endl;
})

TEST_FN(ColoStdEcError, copy, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::not_connected);

	ColoStdEcError err1 = mk_colo_stdec_error(ec);
	ColoStdEcError err2 = err1;  // Copy

	TEST_EQ(err1.code(), err2.code());
	TEST_STR_EQ(err1.e_cat(), err2.e_cat());
	TEST_EQ(err1.details().native().value(), err2.details().native().value());
})

TEST_FN(ColoStdEcError, move, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::connection_reset);

	ColoStdEcError err1 = mk_colo_stdec_error(ec);
	ColoStdEcError err2 = std::move(err1);

	TEST_EQ(err2.code(), ec.value());
	TEST_TRUE(err2.failed());
})

TEST_FN(ColoStdEcError, copy_to_error, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::operation_canceled);

	ColoStdEcError coloErr = mk_colo_stdec_error(ec);
	Error err;
	coloErr.copy_to(&err);

	TEST_EQ(err.code(), ec.value());
	TEST_STR_EQ(err.e_cat(), ec.category().name());
	TEST_TRUE(err.details() != nullptr);
})

TEST_FN(ColoStdEcError, equality, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::bad_address);

	ColoStdEcError err1 = mk_colo_stdec_error(ec);
	ColoStdEcError err2 = mk_colo_stdec_error(ec);

	TEST_TRUE(err1 == err2);
})

TEST_FN(ColoStdEcError, hash, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::not_connected);

	ColoStdEcError err = mk_colo_stdec_error(ec);

	std::size_t h = std::hash<ColoStdEcError>{}(err);
	TEST_TRUE(h != 0);  // Just verify it compiles and runs

	std::unordered_set<ColoStdEcError> errSet;
	errSet.insert(err);
	TEST_EQ(errSet.size(), 1u);
})

// ============================================================================
// is_stdec_error tests
// ============================================================================

TEST_FN(is_stdec_error, identifies_std_errors, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::no_such_file_or_directory);
	Error err = mk_stdec_error(ec);

	TEST_TRUE(is_stdec_error(err));

	// Non-std error should return false
	Error plainErr{42, nullptr};
	TEST_FALSE(is_stdec_error(plainErr));

	// Empty error should return false
	Error emptyErr{};
	TEST_FALSE(is_stdec_error(emptyErr));
})

TEST_FN(is_stdec_error, with_specific_code, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::permission_denied);
	Error err = mk_stdec_error(ec);

	TEST_TRUE(is_stdec_error(err, ec));

	// Different code should return false
	std::error_code other = std::make_error_code(std::errc::no_such_file_or_directory);
	TEST_FALSE(is_stdec_error(err, other));
})

TEST_FN(is_stdec_errc, with_std_errc, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::permission_denied);
	Error err = mk_stdec_error(ec);

	TEST_TRUE(is_stdec_errc(err, std::errc::permission_denied));
	TEST_FALSE(is_stdec_errc(err, std::errc::no_such_file_or_directory));
})

// ============================================================================
// get_stdec_error_code tests
// ============================================================================

TEST_FN(get_stdec_error_code, returns_native, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::io_error);
	Error err = mk_stdec_error(ec);

	const std::error_code* native = get_stdec_error_code(err);
	TEST_TRUE(native != nullptr);
	TEST_EQ(native->value(), ec.value());
	TEST_EQ(&native->category(), &ec.category());

	// Non-std error should return nullptr
	Error plainErr{42, nullptr};
	TEST_TRUE(get_stdec_error_code(plainErr) == nullptr);
})

// ============================================================================
// StdEcError integration tests
// ============================================================================

TEST_FN(StdEcError, equality, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::no_such_file_or_directory);

	Error err1 = mk_stdec_error(ec);
	Error err2 = mk_stdec_error(ec);

	TEST_TRUE(err1 == err2);
	TEST_FALSE(err1 != err2);
})

TEST_FN(StdEcError, ordering, eMulUtContinueOnFail, {
	std::error_code ec1 = std::make_error_code(std::errc::no_such_file_or_directory);
	std::error_code ec2 = std::make_error_code(std::errc::permission_denied);

	Error err1 = mk_stdec_error(ec1);
	Error err2 = mk_stdec_error(ec2);

	// Ordering is by code value
	if (ec1.value() < ec2.value()) {
		TEST_TRUE(err1 < err2);
	} else {
		TEST_TRUE(err2 < err1);
	}

	TEST_FALSE(err1 < err1);  // Not less than self
})

TEST_FN(StdEcError, hash, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::address_in_use);
	Error err = mk_stdec_error(ec);

	std::size_t h = std::hash<Error>{}(err);
	TEST_TRUE(h != 0);

	std::unordered_set<Error> errSet;
	errSet.insert(err);
	TEST_EQ(errSet.size(), 1u);
})

TEST_FN(StdEcError, ostream, eMulUtContinueOnFail, {
	std::error_code ec = std::make_error_code(std::errc::no_such_file_or_directory);
	Error err = mk_stdec_error(ec);

	std::ostringstream oss;
	oss << err;
	std::string output = oss.str();

	std::cout << "  ostream output: " << output << std::endl;

	TEST_TRUE(output.find(std::to_string(ec.value())) != std::string::npos);
	TEST_TRUE(output.length() > 0);
})

TEST_FN(StdEcError, system_category, eMulUtContinueOnFail, {
	// Test with system_category (OS-specific errors)
	std::error_code ec{ENOENT, std::system_category()};
	Error err = mk_stdec_error(ec);

	TEST_EQ(err.code(), ENOENT);
	TEST_TRUE(err.failed());
	TEST_STR_EQ(err.e_cat(), std::system_category().name());

	std::cout << "  System category error: " << err.code() << ": " << err.message() << std::endl;
})

TEST_FN(StdEcError, generic_vs_system_category, eMulUtContinueOnFail, {
	// Same value but different categories
	std::error_code ecGeneric{ENOENT, std::generic_category()};
	std::error_code ecSystem{ENOENT, std::system_category()};

	Error errGeneric = mk_stdec_error(ecGeneric);
	Error errSystem = mk_stdec_error(ecSystem);

	// Same error code value
	TEST_EQ(errGeneric.code(), errSystem.code());

	// But different native categories
	const std::error_code* nativeGeneric = get_stdec_error_code(errGeneric);
	const std::error_code* nativeSystem = get_stdec_error_code(errSystem);

	TEST_TRUE(nativeGeneric != nullptr);
	TEST_TRUE(nativeSystem != nullptr);

	// Categories exist and have valid names
	TEST_TRUE(nativeGeneric->category().name() != nullptr);
	TEST_TRUE(nativeSystem->category().name() != nullptr);
})
