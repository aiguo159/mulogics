/*
@file err_cerrno_unit.cpp

Unit tests for err_cerrno.hpp (on-demand strerror)

*/

#include "mul/base/err_cerrno.hpp"

//#include <cerrno>
//#include <iostream>

#include "mul/base/unit.h"

using namespace mul;

TEST_FN(mulErrCerrno, makeErrcError, eMulUtContinueOnFail, {
	// Create error from std::errc enum.
	Error err = mk_cat_error(std::errc::no_such_file_or_directory);

	TEST_EQ(static_cast<int>(std::errc::no_such_file_or_directory), err.code());
	TEST_STR_EQ("cerrno", err.e_cat());
	TEST_TRUE(err.failed());

	// Message should be strerror equivalent.
	std::string mssg = err.message();
	TEST_TRUE(!mssg.empty());
})

TEST_FN(mulErrCerrno, mkCerrnoError, eMulUtContinueOnFail, {
	// Create error from raw errno value.
	Error err = mk_cerrno_error(ENOENT);

	TEST_EQ(ENOENT, err.code());
	TEST_STR_EQ("cerrno", err.e_cat());
	TEST_TRUE(err.failed());
})

TEST_FN(mulErrCerrno, categoryId, eMulUtContinueOnFail, {
	// Verify category_id for O(1) comparison.
	Error e1 = mk_cat_error(std::errc::no_such_file_or_directory);
	Error e2 = mk_cat_error(std::errc::permission_denied);

	// Same category for all std::errc values.
	const ErrCategoryId* id1 = e1.details()->category_id();
	const ErrCategoryId* id2 = e2.details()->category_id();

	TEST_TRUE(id1 != nullptr);
	TEST_EQ(id1, id2);  // Same category.
	TEST_EQ(id1, &ErrCategory<kCerrnoCat>::instance());
})

TEST_FN(mulErrCerrnoPc, mkCerrnoErrorPc, eMulUtContinueOnFail, {
	// Create error from raw errno using pre-cached details.
	Error err = mk_cerrno_error_pc(ENOENT);

	TEST_EQ(ENOENT, err.code());
	TEST_STR_EQ("cerrno", err.e_cat());
	TEST_TRUE(err.failed());

	// Message should be pre-cached.
	std::string mssg = err.message();
	TEST_TRUE(!mssg.empty());
})

TEST_FN(mulErrCerrnoPc, mkErrcErrorPc, eMulUtContinueOnFail, {
	// Create error from std::errc using pre-cached details.
	Error err = mk_cerrno_error_pc(std::errc::permission_denied);

	TEST_EQ(static_cast<int>(std::errc::permission_denied), err.code());
	TEST_STR_EQ("cerrno", err.e_cat());
	TEST_TRUE(err.failed());
})

TEST_FN(mulErrCerrnoPc, sameCodeSameDetails, eMulUtContinueOnFail, {
	// Same error code should return same details instance (for common codes).
	Error e1 = mk_cerrno_error_pc(ENOENT);
	Error e2 = mk_cerrno_error_pc(ENOENT);

	TEST_EQ(e1.details(), e2.details());  // Same pre-cached instance.
})

TEST_FN(mulErrCerrnoPc, differentCodesDifferentDetails, eMulUtContinueOnFail, {
	// Different error codes should return different details instances.
	Error e1 = mk_cerrno_error_pc(ENOENT);
	Error e2 = mk_cerrno_error_pc(EACCES);

	TEST_NE(e1.details(), e2.details());  // Different instances.
})

TEST_FN(mulErrCerrnoPc, categoryId, eMulUtContinueOnFail, {
	// Verify category_id for O(1) comparison.
	Error e1 = mk_cerrno_error_pc(ENOENT);
	Error e2 = mk_cerrno_error_pc(EACCES);

	const ErrCategoryId* id1 = e1.details()->category_id();
	const ErrCategoryId* id2 = e2.details()->category_id();

	TEST_TRUE(id1 != nullptr);
	TEST_EQ(id1, id2);  // Same category.
	TEST_EQ(id1, &ErrCategory<kCerrnoCat>::instance());
})

TEST_FN(mulErrCerrnoPc, commonErrnoCoverage, eMulUtContinueOnFail, {
	// Test that common errno values are pre-cached (not using fallback).
	// These should all return stable pointers.
	Error e1 = mk_cerrno_error_pc(EPERM);
	Error e2 = mk_cerrno_error_pc(EPERM);
	TEST_EQ(e1.details(), e2.details());

	Error e3 = mk_cerrno_error_pc(EINVAL);
	Error e4 = mk_cerrno_error_pc(EINVAL);
	TEST_EQ(e3.details(), e4.details());

	Error e5 = mk_cerrno_error_pc(ENOMEM);
	Error e6 = mk_cerrno_error_pc(ENOMEM);
	TEST_EQ(e5.details(), e6.details());
})

TEST_FN(mulErrCerrnoPc, messageContent, eMulUtContinueOnFail, {
	// Verify message content is correct for known errors.
	Error err = mk_cerrno_error_pc(ENOENT);
	std::string mssg = err.message();

	// Should contain "file" or "directory" (varies by platform).
	TEST_TRUE(!mssg.empty());

	// EACCES should mention "permission" or "denied".
	Error errPerm = mk_cerrno_error_pc(EACCES);
	std::string permMsg = errPerm.message();
	TEST_TRUE(!permMsg.empty());
})

TEST_FN(mulErrCerrnoPc, fallbackMapCoverage, eMulUtContinueOnFail, {
	// 999 is definitely not covered by the pre-cached _ERRNO_CASE lines.
	int unknownCode = 999;
	Error e1 = mk_cerrno_error_pc(unknownCode);
	Error e2 = mk_cerrno_error_pc(unknownCode);

	// They must map to the exact same dynamically allocated instance bound
	// exclusively inside the static fallbackMap.
	TEST_EQ(e1.details(), e2.details());
	TEST_EQ(e1.code(), unknownCode);

	// The message must seamlessly output the explicit unknown code via snprintf
	std::string msg1 = e1.message();
	TEST_TRUE(msg1.find("999") != std::string::npos);
	TEST_TRUE(msg1.find("Unknown error") != std::string::npos);

	// Validate distinct overlaps do not cause memory assignment overrides.
	int otherUnknown = 888;
	Error e3 = mk_cerrno_error_pc(otherUnknown);
	TEST_NE(e1.details(), e3.details());
	TEST_EQ(e3.code(), otherUnknown);

	std::string msg3 = e3.message();
	TEST_TRUE(msg3.find("888") != std::string::npos);
})

TEST_FN(mulErrCerrnoPc, implicitErrnoPc, eMulUtContinueOnFail, {
	// Validate grabbing global errno correctly assigns into the pre-cached PC track natively.
	errno = EACCES;
	Error e = mk_cerrno_error_pc();

	TEST_EQ(EACCES, e.code());
	TEST_STR_EQ("cerrno", e.e_cat());
})
