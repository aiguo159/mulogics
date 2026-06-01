/**
@file passert_hpp_unit.cpp
@brief Deterministic unit tests for passert.hpp non-crash behavior.
*/

#define MUL_ON_ASSERT_FAIL() ((void)0)
#define MUL_ON_PROG_ERR() ((void)0)
#include "mul/base/passert.hpp"

#include <cstdio>
#include <string>

#include "mul/base/unit.h"

namespace mul {
namespace {

static int g_assertCalls = 0;
static int g_progErrCalls = 0;
static std::string g_lastExpr;
static std::string g_lastMsg;

static void reset_capture()
{
	g_assertCalls = 0;
	g_progErrCalls = 0;
	g_lastExpr.clear();
	g_lastMsg.clear();
}

static void cap_assert_logger(std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	(void)fn;
	(void)file;
	(void)line;
	++g_assertCalls;
	g_lastExpr.assign(expr);
	g_lastMsg.assign(msg);
}

static void cap_prog_err_logger(std::string_view fn, std::string_view file,
		int line, std::string_view msg)
{
	(void)fn;
	(void)file;
	(void)line;
	++g_progErrCalls;
	g_lastMsg.assign(msg);
}

static std::string slurp_file(FILE *file)
{
	std::fflush(file);
	std::fseek(file, 0, SEEK_SET);
	std::string out;
	char buf[256];
	while (true) {
		size_t n = std::fread(buf, 1, sizeof(buf), file);
		if (n == 0) {
			break;
		}
		out.append(buf, n);
	}
	return out;
}

#define MUL_DISABLE_RASSERT
#include "mul/base/passert.hpp"
static int disabled_rassert_side_effects()
{
	int sideEffects = 0;
	MUL_RASSERT(++sideEffects == 1);
	MUL_RASSERT_MSG(++sideEffects == 2, "{}", sideEffects);
	return sideEffects;
}
#undef MUL_DISABLE_RASSERT
#include "mul/base/passert.hpp"

#define MUL_DISABLE_DASSERT
#include "mul/base/passert.hpp"
static int disabled_dassert_side_effects()
{
	int sideEffects = 0;
	MUL_DASSERT(++sideEffects == 1);
	MUL_DASSERT_MSG(++sideEffects == 2, "{}", sideEffects);
	return sideEffects;
}
#undef MUL_DISABLE_DASSERT
#include "mul/base/passert.hpp"

#define MUL_DISABLE_PROG_ERR
#include "mul/base/passert.hpp"
static int disabled_prog_err_side_effects()
{
	int sideEffects = 0;
	MUL_PROG_ERR("{}", ++sideEffects);
	return sideEffects;
}
#undef MUL_DISABLE_PROG_ERR
#include "mul/base/passert.hpp"

TEST_FN(passertHpp, setLoggerSetsBothLoggers, eMulUtContinueOnFail, {
	reset_capture();
	passert_set_logger(cap_assert_logger, cap_prog_err_logger);

	MUL_RASSERT_MSG(0 == 1, "unit-msg {}", 7);
	MUL_PROG_ERR("prog-msg {}", 9);

	TEST_EQ(1, g_assertCalls);
	TEST_EQ(1, g_progErrCalls);
	TEST_STR_EQ("0 == 1", g_lastExpr.c_str());
	TEST_STR_EQ("prog-msg 9", g_lastMsg.c_str());
})

TEST_FN(passertHpp, setLoggersIndividually, eMulUtContinueOnFail, {
	reset_capture();
	passert_use_noop_logger();
	passert_set_assert_logger(cap_assert_logger);
	passert_set_prog_err_logger(cap_prog_err_logger);

	MUL_RASSERT(0);
	MUL_PROG_ERR("prog-only");

	TEST_EQ(1, g_assertCalls);
	TEST_EQ(1, g_progErrCalls);
	TEST_STR_EQ("0", g_lastExpr.c_str());
	TEST_STR_EQ("prog-only", g_lastMsg.c_str());
})

TEST_FN(passertHpp, dummyLoggerDisablesCallbacks, eMulUtContinueOnFail, {
	reset_capture();
	passert_set_logger(cap_assert_logger, cap_prog_err_logger);
	passert_use_noop_logger();

	MUL_RASSERT_MSG(false, "hidden");
	MUL_PROG_ERR("hidden-prog");

	TEST_EQ(0, g_assertCalls);
	TEST_EQ(0, g_progErrCalls);
})

TEST_FN(passertHpp, disableRassertCompilesToNoOp, eMulUtContinueOnFail, {
	TEST_EQ(0, disabled_rassert_side_effects());
})

TEST_FN(passertHpp, disableDassertCompilesToNoOp, eMulUtContinueOnFail, {
	TEST_EQ(0, disabled_dassert_side_effects());
})

TEST_FN(passertHpp, dassertFiresLogger, eMulUtContinueOnFail, {
#ifdef DEBUG
	reset_capture();
	passert_set_assert_logger(cap_assert_logger);

	MUL_DASSERT(1 == 2);
	TEST_EQ(1, g_assertCalls);
	TEST_STR_EQ("1 == 2", g_lastExpr.c_str());
	TEST_STR_EQ("", g_lastMsg.c_str());

	reset_capture();
	MUL_DASSERT_MSG(0, "d={}", 42);
	TEST_EQ(1, g_assertCalls);
	TEST_STR_EQ("d=42", g_lastMsg.c_str());
#endif
})

TEST_FN(passertHpp, disableProgErrCompilesToNoOp, eMulUtContinueOnFail, {
	reset_capture();
	passert_set_prog_err_logger(cap_prog_err_logger);
	TEST_EQ(0, disabled_prog_err_side_effects());
	TEST_EQ(0, g_progErrCalls);
})

TEST_FN(passertHpp, nullptrMapsToNoopPerLogger, eMulUtContinueOnFail, {
	reset_capture();

	// Assert logger disabled (nullptr->noop), prog-err logger still active.
	passert_set_logger(nullptr, cap_prog_err_logger);
	MUL_RASSERT_MSG(false, "assert-hidden");
	MUL_PROG_ERR("prog-visible");

	TEST_EQ(0, g_assertCalls);
	TEST_EQ(1, g_progErrCalls);
	TEST_STR_EQ("prog-visible", g_lastMsg.c_str());

	reset_capture();

	// Prog-err logger disabled (nullptr->noop), assert logger still active.
	passert_set_logger(cap_assert_logger, nullptr);
	MUL_RASSERT(0);
	MUL_PROG_ERR("prog-hidden");

	TEST_EQ(1, g_assertCalls);
	TEST_EQ(0, g_progErrCalls);
	TEST_STR_EQ("0", g_lastExpr.c_str());
})

TEST_FN(passertHpp, noFileInfoLoggerSelectorsAreCallable,
		eMulUtContinueOnFail, {
	// Verify selectors are callable and install loggers.
	passert_use_stderr_logger_no_file_info();
	passert_use_console_logger_no_file_info();

	// Keep test output quiet and leave a deterministic logger state.
	passert_use_noop_logger();

	TEST_TRUE(true);
})

TEST_FN(passertHpp, noFileInfoIoFormat, eMulUtContinueOnFail, {
	{
		FILE *f = std::tmpfile();
		TEST_TRUE(f != nullptr);
		impl::io_assert_logger_no_file_info(
				f, "x > 0", "func_a", "f.cpp", 12, {});
		auto out = slurp_file(f);
		std::fclose(f);
		TEST_STR_EQ("assertion failed (x > 0) in func_a()\n", out.c_str());
	}

	{
		FILE *f = std::tmpfile();
		TEST_TRUE(f != nullptr);
		impl::io_assert_logger_no_file_info(
				f, "x > 0", "func_a", "f.cpp", 12, "msg");
		auto out = slurp_file(f);
		std::fclose(f);
		TEST_STR_EQ("assertion failed (x > 0) in func_a(): msg\n",
				out.c_str());
	}

	{
		FILE *f = std::tmpfile();
		TEST_TRUE(f != nullptr);
		impl::io_prog_err_logger_no_file_info(
				f, "func_b", "f.cpp", 13, {});
		auto out = slurp_file(f);
		std::fclose(f);
		TEST_STR_EQ("Internal error in func_b()\n", out.c_str());
	}

	{
		FILE *f = std::tmpfile();
		TEST_TRUE(f != nullptr);
		impl::io_prog_err_logger_no_file_info(
				f, "func_b", "f.cpp", 13, "boom");
		auto out = slurp_file(f);
		std::fclose(f);
		TEST_STR_EQ("Internal error in func_b(): boom\n", out.c_str());
	}
})

TEST_FN(passertHpp, ioFormatWithFileInfo, eMulUtContinueOnFail, {
	{
		FILE *f = std::tmpfile();
		TEST_TRUE(f != nullptr);
		impl::io_assert_logger(
				f, "x > 0", "func_a", "f.cpp", 12, {});
		auto out = slurp_file(f);
		std::fclose(f);
		TEST_STR_EQ("assertion failed (x > 0) in func_a() @f.cpp#12\n",
				out.c_str());
	}

	{
		FILE *f = std::tmpfile();
		TEST_TRUE(f != nullptr);
		impl::io_assert_logger(
				f, "x > 0", "func_a", "f.cpp", 12, "bad");
		auto out = slurp_file(f);
		std::fclose(f);
		TEST_STR_EQ("assertion failed (x > 0) in func_a() @f.cpp#12: bad\n",
				out.c_str());
	}

	{
		FILE *f = std::tmpfile();
		TEST_TRUE(f != nullptr);
		impl::io_prog_err_logger(
				f, "func_b", "f.cpp", 13, {});
		auto out = slurp_file(f);
		std::fclose(f);
		TEST_STR_EQ("Internal error in func_b() @f.cpp#13\n",
				out.c_str());
	}

	{
		FILE *f = std::tmpfile();
		TEST_TRUE(f != nullptr);
		impl::io_prog_err_logger(
				f, "func_b", "f.cpp", 13, "boom");
		auto out = slurp_file(f);
		std::fclose(f);
		TEST_STR_EQ("Internal error in func_b() @f.cpp#13: boom\n",
				out.c_str());
	}
})

}  // namespace
}  // namespace mul
