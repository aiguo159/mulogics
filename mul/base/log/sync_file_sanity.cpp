/*
@file sync_file_sanity.cpp

*/

#include <thread>

#include "mul/base/kpp_main.h"
#include "mul/base/log/tagger.hpp"
#include "sync_file.hpp"

void write_log_1(int n, int nx)
{
	for (int i = 0; i < n; ++i) {
		MLOG_(eLogLvlInfo, () << "ok " << 123 << ": test");
		MLOG_(eLogLvlError, () << "just a test: " << nx++);
		MLOG_(eLogLvlWarning, () << "just a test: " << nx++);
		MLOG_(eLogLvlNotice, () << "just a test: " << nx++);
		MLOG_(eLogLvlInfo, () << "just a test: " << nx++);
		MLOG_(eLogLvlDbg, () << "just a test: " << nx++);
		MLOG_(eLogLvlVerbose, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra1, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra2, () << "just a test: " << nx++);
		MLOG_(eLogLvlLowest, () << "just a test: " << nx++);
		MLOG_buf(mul::log::mod_(), eLogLvlInfo, &nx, 39, () << "test buffer");
	}
}

KPP_MAIN({
	{
		auto l2f = std::make_shared<mul::log::SyncFile<mul::logtag::FileLine_>>(
				": ", mul::logtag::FileLine_{});
		mul::log::mod_()->set_logger(l2f, l2f);
		mul::log::mod_()->set_lvl(eLogLvlDbg, eLogLvlDbg);

		// Before a file is set to use, no log would be output, but shouldn't crash.
		MLOG_(eLogLvlInfo, () << "ok " << 123 << ": test");
		int nx = 101;
		MLOG_(eLogLvlError, () << "just a test: " << nx++);
		MLOG_(eLogLvlWarning, () << "just a test: " << nx++);

		l2f->set_file("log2file_san.log");

		MLOG_(eLogLvlError, () << "just a test: " << nx++);
		MLOG_(eLogLvlWarning, () << "just a test: " << nx++);
		MLOG_(eLogLvlNotice, () << "just a test: " << nx++);
		MLOG_(eLogLvlInfo, () << "just a test: " << nx++);
		MLOG_(eLogLvlDbg, () << "just a test: " << nx++);
		MLOG_(eLogLvlVerbose, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra1, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra2, () << "just a test: " << nx++);
		MLOG_(eLogLvlLowest, () << "just a test: " << nx++);

		// Test std::format-based logging (.fmt())
		MLOG_(eLogLvlInfo, .fmt("fmt test: {} and {}", 42, "hello"));
		MLOG_(eLogLvlNotice, .fmt("hex: {:#x}, float: {:.2f}", 255, 3.14));

		MLOG_buf(mul::log::mod_(), eLogLvlInfo, &nx, 39,
				() << "test buffer");

		l2f->flush();

		std::thread t1(write_log_1, 10, 0);
		std::thread t2(write_log_1, 10, 100);
		std::thread t3(write_log_1, 10, 200);
		t2.join();
		t3.join();
		t1.join();

		auto l2x = std::make_shared<mul::log::SyncFile<mul::logtag::FileLine_>>(
				": ", mul::logtag::FileLine_{},
				mul::log::file::Opt::truncate, "log2file_s2.log");
		mul::log::mod_()->set_logger(l2x, l2f);
		MLOG_(eLogLvlError, () << "just a test: " << nx++);
		MLOG_(eLogLvlWarning, () << "just a test: " << nx++);
		MLOG_(eLogLvlNotice, () << "just a test: " << nx++);
		MLOG_(eLogLvlInfo, () << "just a test: " << nx++);
		MLOG_(eLogLvlDbg, () << "just a test: " << nx++);
	}

	{
		auto l2x = std::make_shared<
				mul::log::SyncFileRollBySz<mul::logtag::FileLine_>>(
						": ", mul::logtag::FileLine_{}, 512);
		mul::log::mod_()->set_logger(l2x, l2x);
		MLOG_(eLogLvlInfo, () << "ok " << 123 << ": test");

		l2x->set_file("log2file_test.log");

		int nx = 101;
		MLOG_(eLogLvlError, () << "just a test: " << nx++);
		MLOG_(eLogLvlWarning, () << "just a test: " << nx++);
		MLOG_(eLogLvlNotice, () << "just a test: " << nx++);
		MLOG_(eLogLvlInfo, () << "just a test: " << nx++);
		MLOG_(eLogLvlDbg, () << "just a test: " << nx++);
		MLOG_(eLogLvlVerbose, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra1, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra2, () << "just a test: " << nx++);
		MLOG_(eLogLvlLowest, () << "just a test: " << nx++);
		MLOG_buf(mul::log::mod_(), eLogLvlInfo, &nx, 39,
				() << "test buffer");

		// Test std::format-based logging with roll-by-size logger
		MLOG_(eLogLvlInfo, .fmt("fmt values: {} {}", nx, "test string"));
		MLOG_(eLogLvlNotice, .fmt("numbers: {:>8d} {:06.2f}", 42, 1.5));

		auto l2r = std::make_shared<
				mul::log::SyncFileRollBySz<mul::logtag::FileLine_>>(
						": ", mul::logtag::FileLine_{},
						mul::log::file::Opt::rename,
						"log2file_test.log", 10240);
		mul::log::mod_()->set_logger(l2r, l2r);

		MLOG_(eLogLvlInfo, () << "ok " << 123 << ": test");
		MLOG_(eLogLvlError, () << "just a test: " << nx++);
		MLOG_(eLogLvlWarning, () << "just a test: " << nx++);
		MLOG_(eLogLvlNotice, () << "just a test: " << nx++);
		MLOG_(eLogLvlInfo, () << "just a test: " << nx++);
		MLOG_(eLogLvlDbg, () << "just a test: " << nx++);
		MLOG_(eLogLvlVerbose, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra1, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra2, () << "just a test: " << nx++);
		MLOG_(eLogLvlLowest, () << "just a test: " << nx++);
		MLOG_buf(mul::log::mod_(), eLogLvlInfo, &nx, 39, () << "test buffer");
		MLOG_(eLogLvlNotice, () << "just a test: " << nx++);
		MLOG_(eLogLvlInfo, () << "just a test: " << nx++);
		MLOG_(eLogLvlDbg, () << "just a test: " << nx++);
		MLOG_(eLogLvlVerbose, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra1, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra2, () << "just a test: " << nx++);
		MLOG_(eLogLvlLowest, () << "just a test: " << nx++);
		MLOG_buf(mul::log::mod_(), eLogLvlInfo, &nx, 39, () << "test buffer");

		std::thread t1(write_log_1, 10, 0);
		std::thread t2(write_log_1, 10, 100);
		std::thread t3(write_log_1, 10, 200);
		t1.join();
		t2.join(); t3.join();
	}

	return 0;
})
