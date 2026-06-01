/*
@file log_cpp_sanity.cpp

*/

#include "mul/base/ku_main.h"

// Strip levels must be numeric since they're evaluated in preprocessor
// before the enum is defined. eLogLvlDbg = 7.
#define MUL_LOG_STRIP_LVL 7
#define MUL_DBG_STRIP_LVL 7
#include "mul/base/log.hpp"

// Default everything goes to a null sink, so there won't be anything
// printed to the console etc.

// Helper to test that __pLogMod is only evaluated once.
static int g_modCallCount = 0;
static mul::LogModule* get_mod_once() {
	++g_modCallCount;
	return mul::log::mod_();
}

KU_MAIN({
	MLOG_(eLogLvlDbg, () << "ok " << 123 << ": test");

	MLOG_(eLogLvlInfo, .cfl("ok %d: test", 345));

	int nx = 101;
	MLOG(mul::log::mod_(), eLogLvlAlways, () << "just a test: " << nx++);
	MLOG(mul::log::mod_(), eLogLvlInfo, () << "just a test: " << nx++);
	MLOG(mul::log::mod_(), eLogLvlAlert, () << "just a test: " << nx++);
	MLOG_5(mul::log::mod_(), () << "just a test: " << nx++);
	MLOG_if(nx == 101, mul::log::mod_(), eLogLvlInfo,
			() << "just a test: " << nx++);

	mulLogLvl_t lvl = eLogLvlDbg;
	MLOG_v(mul::log::mod_(), lvl, () << "just a test: " << nx++);
	MLOG_if_v(nx == 101, mul::log::mod_(), lvl,
			() << "just a test: " << nx++);
	MLOG_v(mul::log::mod_(), eLogLvlLowest, () << "you shouldn't see me" );

	MLOG_buf(mul::log::mod_(), eLogLvlDbg, &nx, 32, () << "test buffer");
	MLOG_buf(mul::log::mod_(), eLogLvlDbg, &nx, 32,
			.cfl("msg using printf-like log()"));
	MLOG_buf_v(mul::log::mod_(), lvl, &nx, 32, () << "test buffer");

	MLOG_flush(mul::log::mod_());
	MLOG_flush_();

	// Debug log.

	MDBG(mul::log::mod_(), eLogLvlAlways, () << "just a test: " << nx++);
	MDBG(mul::log::mod_(), eLogLvlInfo, () << "just a test: " << nx++);
	MDBG(mul::log::mod_(), eLogLvlAlert, () << "just a test: " << nx++);
	MDBG_5(mul::log::mod_(), () << "just a test: " << nx++);
	MDBG_if(nx == 101, mul::log::mod_(), eLogLvlInfo,
			() << "just a test: " << nx++);
	MDBG_v(mul::log::mod_(), lvl, () << "just a test: " << nx++);
	MDBG_if_v(nx == 101, mul::log::mod_(), lvl,
			() << "just a test: " << nx++);
	MDBG_v(mul::log::mod_(), eLogLvlLowest, () << "you shouldn't see me" );

	MDBG_buf(mul::log::mod_(), eLogLvlDbg, &nx, 32, () << "test buffer");
	MDBG_buf_v(mul::log::mod_(), lvl, &nx, 32, () << "test buffer");

	MDBG_flush(mul::log::mod_());
	MDBG_flush_();

	// Test single evaluation of __pLogMod (verify fix for multiple evaluation).
	// Each macro should only call get_mod_once() exactly once.

	g_modCallCount = 0;
	MLOG_0(get_mod_once(), () << "single eval test");
	if (g_modCallCount != 1) {
		return 1;  // MLOG_0 evaluated __pLogMod multiple times!
	}

	g_modCallCount = 0;
	MLOG_v(get_mod_once(), eLogLvlInfo, () << "single eval test v");
	if (g_modCallCount != 1) {
		return 2;  // MLOG_v evaluated __pLogMod multiple times!
	}

	g_modCallCount = 0;
	MLOG_buf(get_mod_once(), eLogLvlInfo, &nx, 4, () << "single eval buf");
	if (g_modCallCount != 1) {
		return 3;  // MLOG_buf evaluated __pLogMod multiple times!
	}

	g_modCallCount = 0;
	MLOG_buf_v(get_mod_once(), lvl, &nx, 4, () << "single eval buf_v");
	if (g_modCallCount != 1) {
		return 4;  // MLOG_buf_v evaluated __pLogMod multiple times!
	}

	g_modCallCount = 0;
	MLOG_flush(get_mod_once());
	if (g_modCallCount != 1) {
		return 5;  // MLOG_flush evaluated __pLogMod multiple times!
	}

	g_modCallCount = 0;
	MLOG_if_v(true, get_mod_once(), lvl, () << "single eval if_v");
	if (g_modCallCount != 1) {
		return 6;  // MLOG_if_v evaluated __pLogMod multiple times!
	}

	// Test MDBG single evaluation (only runs in DEBUG builds).
	g_modCallCount = 0;
	MDBG_0(get_mod_once(), () << "single eval dbg test");
#ifdef DEBUG
	if (g_modCallCount != 1) {
		return 7;  // MDBG_0 evaluated __pLogMod multiple times!
	}
#endif

	g_modCallCount = 0;
	MDBG_v(get_mod_once(), eLogLvlInfo, () << "single eval dbg_v");
#ifdef DEBUG
	if (g_modCallCount != 1) {
		return 8;  // MDBG_v evaluated __pLogMod multiple times!
	}
#endif

	g_modCallCount = 0;
	MDBG_buf(get_mod_once(), eLogLvlInfo, &nx, 4, () << "single eval dbg buf");
#ifdef DEBUG
	if (g_modCallCount != 1) {
		return 9;  // MDBG_buf evaluated __pLogMod multiple times!
	}
#endif

	g_modCallCount = 0;
	MDBG_flush(get_mod_once());
#ifdef DEBUG
	if (g_modCallCount != 1) {
		return 10;  // MDBG_flush evaluated __pLogMod multiple times!
	}
#endif

	// Test all MLOG level macros.
	MLOG_1(mul::log::mod_(), () << "level 1");
	MLOG_2(mul::log::mod_(), () << "level 2");
	MLOG_3(mul::log::mod_(), () << "level 3");
	MLOG_4(mul::log::mod_(), () << "level 4");
	MLOG_6(mul::log::mod_(), () << "level 6");
	// MLOG_7 and above are stripped by MUL_LOG_STRIP_LVL.

	// Test all MDBG level macros.
	MDBG_1(mul::log::mod_(), () << "dbg level 1");
	MDBG_2(mul::log::mod_(), () << "dbg level 2");
	MDBG_3(mul::log::mod_(), () << "dbg level 3");
	MDBG_4(mul::log::mod_(), () << "dbg level 4");
	MDBG_6(mul::log::mod_(), () << "dbg level 6");

	// Test named level aliases.
	MLOG_ALWAYS(mul::log::mod_(), () << "always");
	MLOG_FATAL(mul::log::mod_(), () << "fatal");
	MLOG_ALERT(mul::log::mod_(), () << "alert");
	MLOG_CRITICAL(mul::log::mod_(), () << "critical");
	MLOG_ERROR(mul::log::mod_(), () << "error");
	MLOG_WARNING(mul::log::mod_(), () << "warning");
	MLOG_NOTICE(mul::log::mod_(), () << "notice");
	MLOG_INFO(mul::log::mod_(), () << "info");

	// Test default module underscore variants.
	MLOG_0_(() << "default mod level 0");
	MLOG_1_(() << "default mod level 1");
	MLOG_ALWAYS_(() << "default mod always");
	MLOG_ERROR_(() << "default mod error");

	// Test null logger access.
	mul::LogModule *pNullMod = mul::log::logmod_null();
	MLOG(pNullMod, eLogLvlAlways, () << "to null module");

	// Test MLOG_SHOULD / MDBG_SHOULD.
	if (MLOG_SHOULD(mul::log::mod_(), eLogLvlInfo)) {
		// This branch is taken if log level allows info.
	}
	if (MDBG_SHOULD(mul::log::mod_(), eLogLvlDbg)) {
		// This branch is taken if dbg level allows dbg.
	}
	// Default module variants.
	if (MLOG_SHOULD_(eLogLvlError)) {
		// ok
	}
	if (MDBG_SHOULD_(eLogLvlDbg)) {
		// ok
	}

	// Test std::format-based logging (.fmt()).
	MLOG_(eLogLvlInfo, .fmt("std::format test: {} and {}", 42, "hello"));
	MLOG_(eLogLvlInfo, .fmt("hex: {:#x}, float: {:.2f}", 255, 3.14159));
	MLOG(mul::log::mod_(), eLogLvlError,
			.fmt("formatted error: code={}, msg={}", -1, "test error"));
	MLOG_INFO(mul::log::mod_(), .fmt("info with format: {}", nx));

	// Test .fmt() with different types.
	std::string strVal = "string value";
	MLOG_(eLogLvlInfo, .fmt("string: {}, ptr: {}", strVal, (void*)&nx));

	// Test .fmt() in debug macros.
	MDBG_(eLogLvlInfo, .fmt("debug format: {} {}", "test", 123));
	MDBG(mul::log::mod_(), eLogLvlError, .fmt("debug error: {}", "err msg"));

	return 0;
})
