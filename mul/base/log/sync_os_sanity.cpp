/*
@file sync_os_sanity.cpp

*/

//#include <string>

#include "mul/base/kpp_main.h"
#include "mul/base/log/sync_os.hpp"
#include "mul/base/log/tagger.hpp"
#include "mul/base/xio.h"

KPP_MAIN({
	auto l2c = std::make_shared<
			mul::log::SyncOs<mul::logtag::FileLine<>>>(std::cout, ": ");
	auto l2d = std::make_shared<
			mul::log::SyncOs<mul::logtag::NameLvl<>>>(std::cout, ": ");
	mul::log::mod_()->set_logger(l2c, l2d);
	mul::log::mod_()->set_lvl(eLogLvlDbg, eLogLvlDbg);

	MLOG_(eLogLvlInfo, () << "ok " << 123 << ": test");

	mul::LogModule *logMod = mul::log::mod_();
	MLOG(logMod, eLogLvlInfo, .cfl("printf-like log() works! %d", 92));

	int nx = 101;
	MUL_PRINTF("\n==========\n\n");
	MLOG(logMod, eLogLvlAlways, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlFatal, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlAlert, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlCritical, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlError, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlWarning, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlNotice, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlInfo, .cfl<64>("just a test: %d", nx++));
	MLOG(logMod, eLogLvlDbg, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlVerbose, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlXtra1, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlXtra2, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlLowest, () << "just a test: " << nx++);

	// Test std::format-based logging (.fmt()).
	MUL_PRINTF("\n=== std::format tests ===\n");
	MLOG(logMod, eLogLvlInfo, .fmt("std::format: {} and {}", 42, "hello"));
	MLOG(logMod, eLogLvlError, .fmt("hex: {:#x}, float: {:.3f}", 0xABCD, 2.71828));
	MLOG(logMod, eLogLvlWarning, .fmt("formatted: code={}, val={}", nx, "test"));

	const char sBuf[] = "something";
	MLOG_buf(mul::log::mod_(), eLogLvlInfo, sBuf, 39, () << "test buffer");

	auto l2x = std::make_shared<mul::log::SyncOsMx<mul::logtag::FileLine<>>>(
			std::cout, ": ");
	mul::log::mod_()->set_logger(l2x, l2x);

	unsigned int ny = 280;
	MUL_PRINTF("\n==========\n\n");
	MLOG_ALWAYS(logMod, () << "sure " << "why " << ny++);
	MLOG_FATAL(logMod, () << "sure " << "why " << ny++);
	MLOG_ALERT(logMod, () << "sure " << "why " << ny++);
	MLOG_CRITICAL(logMod, .cfl<128>("sure %s: %d", "why", ny++));
	MLOG_ERROR(logMod, .fmt("std::format in MLOG_ERROR: {}", ny++));
	MLOG_WARNING(logMod, () << "sure " << "why " << ny++);
	MLOG_NOTICE(logMod, () << "sure " << "why " << ny++);
	MLOG_INFO(logMod, .fmt("std::format in MLOG_INFO: val={}", ny++));
	MLOG_DBG(logMod, () << "sure " << "why " << ny++);
	MLOG_VERBOSE(logMod, .cfl("shouldn't %s %d", "see me", ny++));
	MLOG_XTRA_1(logMod, () << "shouldn't  " << "why " << ny++);
	MLOG_XTRA_2(logMod, () << "shouldn't  " << "why " << ny++);
	MLOG_LOWEST(logMod, () << "shouldn't  " << "why " << ny++);

	MLOG_flush(logMod);

	auto l2b = std::make_shared<mul::log::SyncOsBuf<mul::logtag::FileLine<>>>(
			": ", mul::logtag::FileLine(), std::ref(std::cout));
	mul::log::mod_()->set_logger(l2b, l2b);

	nx = 101;
	MUL_PRINTF("\n==========\n\n");
	MLOG_0(logMod, () << "why aha " << "ok " << nx++);
	MLOG_1(logMod, () << "why aha " << "ok " << nx++);
	MLOG_2(logMod, () << "why aha " << "ok " << nx++);
	MLOG_3(logMod, () << "why aha " << "ok " << nx++);
	MLOG_4(logMod, .cfl("why aha %s %d", "ok", nx++));
	MLOG_5(logMod, () << "why aha " << "ok " << nx++);
	MLOG_6(logMod, () << "why aha " << "ok " << nx++);
	MLOG_7(logMod, () << "why aha " << "ok " << nx++);
	MLOG_8(logMod, .cfl("shouldn't ok ", nx++));
	MLOG_9(logMod, () << "shouldn't " << "ok " << nx++);
	MLOG_10(logMod, () << "shouldn't " << "ok " << nx++);
	MUL_PRINTF("\n==========\n\n");

	mul::log::mod_()->set_lvl(eLogLvlLowest, eLogLvlLowest);
	nx = 880;
	MLOG_(eLogLvlDbg, () << "app-log " << "ok " << nx++);
	MLOG_(eLogLvlInfo, () << "app-log " << "ok " << nx++);
	MLOG_INFO_(() << "app-log " << "ok " << nx++);
	MLOG_VERBOSE_(() << "app-log " << "ok " << nx++);
	MLOG_0_(() << "app-log " << "ok " << nx++);
	MLOG_1_(() << "app-log " << "ok " << nx++);
	MLOG_2_(() << "app-log " << "ok " << nx++);
	MLOG_3_(.cfl("app-log %s %d", "ok", nx++));
	MLOG_4_(() << "app-log " << "ok " << nx++);
	MLOG_5_(() << "app-log " << "ok " << nx++);
	MLOG_6_(() << "app-log " << "ok " << nx++);
	MLOG_7_(.cfl("app-log %s %d", "ok", nx++));
	MLOG_8_(() << "app-log " << "ok " << nx++);
	MLOG_9_(() << "app-log " << "ok " << nx++);
	// @todo: output u8 in C++20
	//MLOG_10_(() << (std::u8string)(u8"中国 vs. 美国 ") << "ok " << nx++);

	MLOG_buf_(eLogLvlDbg, &nx, 39,
			.cfl("app-log test buffer: %s %d", "another", 97));
	int lvl = 5;
	MLOG_buf_v_(lvl, &nx, 27, () << "app-log buffer " << "ok " << nx++);

	MLOG_flush_();

	auto l2m = std::make_shared<mul::log::SyncOsBufMx<mul::logtag::FileLine<>>>(
			": ", mul::logtag::FileLine(), std::ref(std::cout));
	mul::log::mod_()->set_logger(l2m, l2m);

	mul::log::mod_()->set_lvl(eLogLvlDbg, eLogLvlDbg);
	nx = 101;
	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));
	MDBG(logMod, eLogLvlAlways, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlFatal, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlAlert, .cfl("just a test: %d", nx++));
	MDBG(logMod, eLogLvlCritical, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlError, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlWarning, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlNotice, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlInfo, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlDbg, .cfl("just a test: %d", nx++));
	MDBG(logMod, eLogLvlVerbose, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlXtra1, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlXtra2, () << "just a test: " << nx++);
	MDBG(logMod, eLogLvlLowest, () << "just a test: " << nx++);

	MDBG_buf(mul::log::mod_(), eLogLvlInfo, &nx, 39, () << "test buffer");
	MDBG_buf_v(mul::log::mod_(), lvl, &nx, 26,
			.cfl("test buffer: %s %d", "another", 97));

	MDBG_flush(logMod);

	ny = 280;
	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));
	MDBG_ALWAYS(logMod, () << "sure " << "why " << ny++);
	MDBG_FATAL(logMod, () << "sure " << "why " << ny++);
	MDBG_ALERT(logMod, () << "sure " << "why " << ny++);
	MDBG_CRITICAL(logMod, () << "sure " << "why " << ny++);
	MDBG_ERROR(logMod, () << "sure " << "why " << ny++);
	MDBG_WARNING(logMod, () << "sure " << "why " << ny++);
	MDBG_NOTICE(logMod, () << "sure " << "why " << ny++);
	MDBG_INFO(logMod, () << "sure " << "why " << ny++);
	MDBG_DBG(logMod, () << "sure " << "why " << ny++);
	MDBG_VERBOSE(logMod, .cfl("shouldn't %s %d", "see me", ny++));
	MDBG_XTRA_1(logMod, () << "shouldn't  " << "why " << ny++);
	MDBG_XTRA_2(logMod, () << "shouldn't  " << "why " << ny++);
	MDBG_LOWEST(logMod, () << "shouldn't  " << "why " << ny++);

	nx = 101;
	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));
	MDBG_0(logMod, () << "why aha " << "ok " << nx++);
	MDBG_1(logMod, () << "why aha " << "ok " << nx++);
	MDBG_2(logMod, .cfl("why aha %s %d", "ok", nx++));
	MDBG_3(logMod, () << "why aha " << "ok " << nx++);
	MDBG_4(logMod, () << "why aha " << "ok " << nx++);
	MDBG_5(logMod, () << "why aha " << "ok " << nx++);
	MDBG_6(logMod, () << "why aha " << "ok " << nx++);
	MDBG_7(logMod, .cfl("why aha %s %d", "ok", nx++));
	MDBG_8(logMod, () << "shouldn't " << "ok " << nx++);
	MDBG_9(logMod, () << "shouldn't " << "ok " << nx++);
	MDBG_10(logMod, () << "shouldn't " << "ok " << nx++);

	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));

	mul::log::mod_()->set_lvl(eLogLvlLowest, eLogLvlLowest);
	nx = 880;
	MDBG_(eLogLvlDbg, () << "app-log " << "ok " << nx++);
	MDBG_(eLogLvlInfo, () << "app-log " << "ok " << nx++);
	MDBG_INFO_(() << "app-log " << "ok " << nx++);
	MDBG_VERBOSE_(() << "app-log " << "ok " << nx++);
	MDBG_0_(() << "app-log " << "ok " << nx++);
	MDBG_1_(.cfl("app-log %s %d", "ok", nx++));
	MDBG_2_(() << "app-log " << "ok " << nx++);
	MDBG_3_(() << "app-log " << "ok " << nx++);
	MDBG_4_(() << "app-log " << "ok " << nx++);
	MDBG_5_(() << "app-log " << "ok " << nx++);
	MDBG_6_(.cfl("app-log %s %d", "ok", nx++));
	MDBG_7_(() << "app-log " << "ok " << nx++);
	MDBG_8_(() << "app-log " << "ok " << nx++);
	MDBG_9_(() << "app-log " << "ok " << nx++);
	MDBG_10_(() << "app-log " << "ok " << nx++);

	MDBG_buf_(eLogLvlDbg, &nx, 39,
			.cfl("app-log test buffer: %s %d", "another", 97));
	MDBG_buf_v_(lvl, &nx, 26, () << "app-log test buffer");

	MUL_PRINTF("\n");

	return 0;
})
