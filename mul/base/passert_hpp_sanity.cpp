/*
@file passert_hpp_sanity.cpp

Manual sanity test for passert.hpp.

Usage: passert_hpp_sanity [n]
   0  — all asserts pass (no failure)
   1  — MUL_DASSERT(0): debug assert, no message
   2  — MUL_DASSERT_MSG(0, ...): debug assert, with message
   3  — MUL_RASSERT(0): runtime assert, no message
   4  — MUL_RASSERT_MSG(0, ...): runtime assert, with message
   5  — MUL_PROG_ERR(...): program error
   6  — MUL_CASSERT: compile-time asserts (always verified)
   7  — custom logger: redirect output to stdout, then assert
   8  — dummy logger: assert fires but no output
   9  — re-include to disable RASSERT, then RASSERT should be no-op
	10  — no-file-info logger output format (manual check)
*/

#include "mul/base/passert.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

// ============================================================================
// Compile-time asserts — verified at build time, not at runtime
// ============================================================================

MUL_CASSERT(sizeof(int) >= 2);
MUL_CASSERT_MSG(sizeof(void*) >= 4, "pointer must be at least 32 bits");

// ============================================================================
// Helpers
// ============================================================================

static std::string g_capturedOutput;

static void setup_capture_logger()
{
	// Replace default loggers with ones that capture output to a string.
	mul::passert_set_logger(
		[](std::string_view expr, std::string_view fn,
				std::string_view file, int line, std::string_view msg) {
			g_capturedOutput += "ASSERT: ";
			g_capturedOutput.append(expr);
			if (!msg.empty()) { g_capturedOutput += ": "; g_capturedOutput.append(msg); }
			g_capturedOutput += '\n';
			(void)fn; (void)file; (void)line;
		},
		[](std::string_view fn, std::string_view file, int line,
				std::string_view msg) {
			g_capturedOutput += "PROGERR: ";
			g_capturedOutput.append(msg);
			g_capturedOutput += '\n';
			(void)fn; (void)file; (void)line;
		}
	);
}

// ============================================================================
// Test cases
// ============================================================================

static void test_all_pass()
{
	int x = 42;
	MUL_RASSERT(x == 42);
	MUL_RASSERT_MSG(x > 0, "x must be positive, got {}", x);
	MUL_DASSERT(x != 0);
	MUL_DASSERT_MSG(x < 100, "x={} should be < 100", x);
	std::printf("test_all_pass: all assertions passed\n");
}

static void test_custom_logger()
{
	setup_capture_logger();
	// Define override before re-include; re-include derives _MUL_ASSERT_FAIL
	// from MUL_ON_ASSERT_FAIL (no redefinition warning — header never defines it).
#define MUL_ON_ASSERT_FAIL() ((void)0)
#include "mul/base/passert.hpp"

	int v = 7;
	g_capturedOutput.clear();
	MUL_RASSERT(v == 0);   // fires, logs, but doesn't abort

	if (g_capturedOutput.find("ASSERT") != std::string::npos)
		std::printf("test_custom_logger: captured output OK\n");
	else
		std::printf("test_custom_logger: FAILED — expected capture\n");

	mul::passert_use_stderr_logger();
	// Restore: undef flag, re-include derives default (abort).
#undef MUL_ON_ASSERT_FAIL
#include "mul/base/passert.hpp"
}

static void test_dummy_logger()
{
	mul::passert_use_noop_logger();
	// Override action to suppress abort (logger already silenced).
#define MUL_ON_ASSERT_FAIL() ((void)0)
#include "mul/base/passert.hpp"

	std::printf("test_dummy_logger: firing assert (no output expected)...\n");
	MUL_RASSERT(1 == 2);
	std::printf("test_dummy_logger: done (no output = pass)\n");

	mul::passert_use_stderr_logger();
	// Restore.
#undef MUL_ON_ASSERT_FAIL
#include "mul/base/passert.hpp"
}

static void test_disable_rassert()
{
#define MUL_DISABLE_RASSERT
#include "mul/base/passert.hpp"

	// This must compile to a no-op and never fire.
	MUL_RASSERT(0 == 1);
	MUL_RASSERT_MSG(0 == 1, "should not fire");
	std::printf("test_disable_rassert: RASSERT disabled — no-op confirmed\n");

#undef MUL_DISABLE_RASSERT
#include "mul/base/passert.hpp"
}

static void test_no_file_info_logger()
{
	mul::passert_use_stderr_logger_no_file_info();

#define MUL_ON_ASSERT_FAIL() ((void)0)
#define MUL_ON_PROG_ERR() ((void)0)
#include "mul/base/passert.hpp"

	std::printf("test_no_file_info_logger: check stderr output has no @file#line\n");
	MUL_RASSERT_MSG(0 == 1, "no-file-info assert path");
	MUL_PROG_ERR("no-file-info prog-err path");

	mul::passert_use_stderr_logger();

#undef MUL_ON_PROG_ERR
#undef MUL_ON_ASSERT_FAIL
#include "mul/base/passert.hpp"
}

// ============================================================================
// main
// ============================================================================

int main(int argc, const char *argv[])
{
	int testCase = 0;
	if (argc > 1)
		testCase = std::atoi(argv[1]);

	switch (testCase) {
	case 0:
		test_all_pass();
		test_custom_logger();
		test_dummy_logger();
		test_disable_rassert();
		break;
	case 1: {
		int x = 0;
		MUL_DASSERT(x != 0);   // fires only in DEBUG build
		(void)x;               // suppress unused-variable in non-debug builds
		std::printf("(non-debug build: MUL_DASSERT skipped)\n");
		break;
	}
	case 2: {
		int x = 0;
		MUL_DASSERT_MSG(x != 0, "x is zero — case {}", testCase);
		(void)x;               // suppress unused-variable in non-debug builds
		std::printf("(non-debug build: MUL_DASSERT_MSG skipped)\n");
		break;
	}
	case 3:
		MUL_RASSERT(0);
		break;
	case 4:
		MUL_RASSERT_MSG(0 == 1, "always false — case {}", testCase);
		break;
	case 5:
		MUL_PROG_ERR("program error test — case={}", testCase);
		break;
	case 6:
		// Compile-time asserts verified at top of file; just report.
		std::printf("MUL_CASSERT: passed at compile time\n");
		break;
	case 7:
		test_custom_logger();
		break;
	case 8:
		test_dummy_logger();
		break;
	case 9:
		test_disable_rassert();
		break;
	case 10:
		test_no_file_info_logger();
		break;
	default:
		std::printf("usage: %s [0..10]\n", argv[0]);
		break;
	}
	return 0;
}
