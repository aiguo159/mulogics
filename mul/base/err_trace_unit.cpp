/*
@file err_trace_unit.cpp

*/

#include "mul/base/err_trace.hpp"

#include <iostream>

#include "mul/base/error.hpp"
//#include "mul/base/alloc_observer.hpp"
#include "mul/base/unit.h"

using namespace mul;

bool f1(ErrTrace<Error> *et) {
	auto *sm = DynaStrErrMssg<"mul">::mk("some");
	MUL_ERROR_TRACE_SET(et, 101, sm);
	return false;
}

void f2(ErrTrace<Error> *et) {
	if (!f1(et)) {
		MUL_ERROR_TRACE_ADD(et);
	}
}

TEST_FN(mulError, trace, eMulUtContinueOnFail, {
	ErrTrace<Error> et;
	f2(&et);
	std::cout << "error: " << et.code() << ": " << et.message() << "\ntrace:\n";
	et.trace(std::cout);
})

// ============================================================================
// TracedErrDetails Tests
// ============================================================================

// Define a test error enum for TracedErrDetails tests.
MUL_DEF_ERR_ENUM(TraceTestErr, kNone, kFileNotFound, kPermissionDenied)
MUL_DEF_ERR_MSGS(TraceTestErr, "trace_test",
	"Success", "File not found", "Permission denied")

// Simulate a low-level function that creates an error.
Error read_file_impl() {
	return mk_cat_error(TraceTestErr::kFileNotFound);
}

// Middle layer that adds trace.
Error read_config() {
	Error err = read_file_impl();
	if (err) {
		return MUL_ADD_ERR_TRACE(err);
	}
	return {};
}

// Higher layer that adds another trace.
Error load_settings() {
	Error err = read_config();
	if (err) {
		return MUL_ADD_ERR_TRACE(err);
	}
	return {};
}

// Top layer that adds final trace.
Error initialize_app() {
	Error err = load_settings();
	if (err) {
		return MUL_ADD_ERR_TRACE(err);
	}
	return {};
}

TEST_FN(mulTracedErr, basicUsage, eMulUtContinueOnFail, {
	Error err = initialize_app();

	// Error should have the original code and category.
	TEST_EQ(static_cast<int>(TraceTestErr::kFileNotFound), err.code());
	TEST_STR_EQ("trace_test", err.e_cat());
	TEST_STR_EQ("File not found", err.message().c_str());

	// Should be traced.
	auto* traced = as_traced(err);
	TEST_NE(nullptr, traced);

	if (traced) {
		// Should have 3 trace locations (read_config, load_settings, initialize_app).
		const auto& slocTrace = traced->trace();
		TEST_EQ(3u, slocTrace.size());

		// Print trace for visual inspection.
		std::cout << "  Trace (" << slocTrace.size() << " frames):\n";
		slocTrace.trace(std::cout, "    ");
	}
})

TEST_FN(mulTracedErr, causePreserved, eMulUtContinueOnFail, {
	Error err = initialize_app();

	auto* traced = as_traced(err);
	TEST_NE(nullptr, traced);

	if (traced) {
		// Cause should be the original EnumErrDetails.
		ErrDetails* cause = traced->cause();
		TEST_NE(nullptr, cause);
		TEST_STR_EQ("trace_test", cause->e_cat());
	}
})

TEST_FN(mulTracedErr, cloneWorks, eMulUtContinueOnFail, {
	Error err1 = initialize_app();
	Error err2 = err1;  // Copy (uses clone).

	// Both should have same code and message.
	TEST_EQ(err1.code(), err2.code());
	TEST_STR_EQ(err1.message().c_str(), err2.message().c_str());

	// Both should be traced with same number of frames.
	auto* traced1 = as_traced(err1);
	auto* traced2 = as_traced(err2);
	TEST_NE(nullptr, traced1);
	TEST_NE(nullptr, traced2);

	if (traced1 && traced2) {
		TEST_EQ(traced1->trace().size(), traced2->trace().size());
		// But they should be different objects.
		TEST_NE(traced1, traced2);
	}
})

TEST_FN(mulTracedErr, noErrorNoTrace, eMulUtContinueOnFail, {
	Error ok;
	Error traced = MUL_ADD_ERR_TRACE(ok);

	// No error means no trace added.
	TEST_FALSE(traced.failed());
	TEST_EQ(nullptr, as_traced(traced));
})

TEST_FN(mulTracedErr, makeErrTraced, eMulUtContinueOnFail, {
	auto* details = DynaStrErrMssg<"custom">::mk("custom error message");
	Error err = MUL_MAKE_ERR_TRACED(42, details);

	TEST_EQ(42, err.code());
	TEST_STR_EQ("custom", err.e_cat());
	TEST_STR_EQ("custom error message", err.message().c_str());

	auto* traced = as_traced(err);
	TEST_NE(nullptr, traced);
	if (traced) {
		// Should have 1 trace location.
		TEST_EQ(1u, traced->trace().size());
	}
})

TEST_FN(mulTracedErr, categoryIdPreserved, eMulUtContinueOnFail, {
	Error err = initialize_app();

	// Category ID should still work through TracedErrDetails.
	const ErrCategoryId* catId = err.details()->category_id();
	TEST_NE(nullptr, catId);

	// Should match the original enum's category.
	const ErrCategoryId* enumCatId = ErrEnumCategory<TraceTestErr>::get();
	TEST_EQ(catId, enumCatId);
})

TEST_FN(mulTracedErr, equivalenceWorks, eMulUtContinueOnFail, {
	Error err = initialize_app();

	// is_equivalent should still work through TracedErrDetails.
	TEST_TRUE(is_equivalent(err, TraceTestErr::kFileNotFound));
	TEST_FALSE(is_equivalent(err, TraceTestErr::kPermissionDenied));
})

// ============================================================================
// Colocated TracedErrDetails Tests
// ============================================================================

// Simulates a function that takes an inbound error argument with tracing.
void do_work_with_trace(int shouldFail,
                        ColoError<ColoTracedErrDetails<>>* err) {
	if (shouldFail == 1) {
		auto* cause = DynaStrErrMssg<"work">::mk("first failure");
		err->assign(1, ColoTracedErrDetails<>{cause});
		MUL_COLO_ERR_TRACE_ADD(err);
	} else if (shouldFail == 2) {
		auto* cause = DynaStrErrMssg<"work">::mk("second failure");
		err->assign(2, ColoTracedErrDetails<>{cause});
		MUL_COLO_ERR_TRACE_ADD(err);
	}
}

// Middle layer that calls do_work_with_trace.
void process_with_trace(int shouldFail,
                        ColoError<ColoTracedErrDetails<>>* err) {
	do_work_with_trace(shouldFail, err);
	if (err->failed()) {
		MUL_COLO_ERR_TRACE_ADD(err);  // Add this location to trace.
	}
}

TEST_FN(mulTracedErr, colocatedUsage, eMulUtContinueOnFail, {
	ColoError<ColoTracedErrDetails<>> err;

	// No error initially.
	TEST_FALSE(err.failed());

	// Trigger an error.
	process_with_trace(1, &err);

	TEST_TRUE(err.failed());
	TEST_EQ(1, err.code());
	TEST_STR_EQ("work", err.e_cat());
	TEST_STR_EQ("first failure", err.message().c_str());

	// Should have 2 trace locations (do_work_with_trace, process_with_trace).
	const auto& slocTrace = err.details().trace();
	TEST_EQ(2u, slocTrace.size());

	std::cout << "  ColoError trace (" << slocTrace.size() << " frames):\n";
	slocTrace.trace(std::cout, "    ");
})

TEST_FN(mulTracedErr, colocatedCopyToError, eMulUtContinueOnFail, {
	ColoError<ColoTracedErrDetails<>> coloErr;
	process_with_trace(2, &coloErr);

	// Copy to a regular Error.
	Error err;
	coloErr.copy_to(&err);

	TEST_EQ(coloErr.code(), err.code());
	TEST_STR_EQ(coloErr.e_cat(), err.e_cat());
	TEST_STR_EQ(coloErr.message().c_str(), err.message().c_str());

	// The copied Error should also be traced.
	auto* traced = as_traced(err);
	TEST_NE(nullptr, traced);
	if (traced) {
		TEST_EQ(coloErr.details().trace().size(),
		        traced->trace().size());
	}
})
