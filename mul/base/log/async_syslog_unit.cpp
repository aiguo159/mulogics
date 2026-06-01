/*
@file async_syslog_unit.cpp

Unit tests for async syslog logger.

Note: These tests verify the async infrastructure works with syslog writer.
Actual syslog output is not verified (would require reading from syslog).

*/

#include <chrono>
#include <thread>

#include "mul/base/unit.h"
#include "async_syslog.hpp"
#include "tagger.hpp"

// Clang TSA can't handle the async mutex patterns.
CLANG_DIAG_OFF_THREAD_SAFETY

namespace mul {
namespace log {

TEST_FN(async_syslog, basic_write, eMulUtContinueOnFail, {
	// Initialize syslog
	to_syslog_init("async_syslog_unit", LOG_PID | LOG_NDELAY);

	{
		// Create async syslog logger
		using Logger_t = AsyncToSyslog<logtag::Empty, 100>;
		auto logger = std::make_shared<Logger_t>(": ", logtag::Empty());

		mul::log::mod_()->set_logger(logger, logger);
		mul::log::mod_()->set_lvl(eLogLvlDbg, eLogLvlDbg);

		// Write some log messages
		MLOG_(eLogLvlInfo, () << "async syslog test 1");
		MLOG_(eLogLvlWarning, () << "async syslog test 2");
		MLOG_(eLogLvlError, () << "async syslog test 3");

		// Flush
		logger->flush();
	}  // Logger destructor waits for writer thread

	// If we get here without hanging, the test passes
	TEST_TRUE(true);
})

TEST_FN(async_syslog, queue_stats, eMulUtContinueOnFail, {
	to_syslog_init("async_syslog_unit", LOG_PID | LOG_NDELAY);

	using Writer_t = AsyncQuedWriter<_priv::Str2Syslog, DroppingQuPolicy<100>>;
	Writer_t writer;

	// Write some messages
	for (int i = 0; i < 10; ++i) {
		LogAttr attr{"test", "test", 0, eLogLvlInfo};
		writer.write(attr, std::string("message ") + std::to_string(i));
	}

	// Give time for writer thread to process
	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	// Check enqueue count
	TEST_EQ(10u, writer.enqueue_count());

	// Dequeue count should eventually reach 10
	int retries = 100;
	while (writer.dequeue_count() < 10 && retries-- > 0) {
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	TEST_EQ(10u, writer.dequeue_count());
})

TEST_FN(async_syslog, priority_mapping, eMulUtContinueOnFail, {
	// Test that priority mapping works correctly
	TEST_EQ(LOG_EMERG, _priv::to_syslog_priority(eLogLvlFatal));
	TEST_EQ(LOG_ALERT, _priv::to_syslog_priority(eLogLvlAlert));
	TEST_EQ(LOG_CRIT, _priv::to_syslog_priority(eLogLvlCritical));
	TEST_EQ(LOG_ERR, _priv::to_syslog_priority(eLogLvlError));
	TEST_EQ(LOG_WARNING, _priv::to_syslog_priority(eLogLvlWarning));
	TEST_EQ(LOG_NOTICE, _priv::to_syslog_priority(eLogLvlNotice));
	TEST_EQ(LOG_INFO, _priv::to_syslog_priority(eLogLvlInfo));
	TEST_EQ(LOG_DEBUG, _priv::to_syslog_priority(eLogLvlDbg));

	// Levels > 7 should be clamped to LOG_DEBUG
	TEST_EQ(LOG_DEBUG, _priv::to_syslog_priority(eLogLvlVerbose));
	TEST_EQ(LOG_DEBUG, _priv::to_syslog_priority(eLogLvlXtra1));
	TEST_EQ(LOG_DEBUG, _priv::to_syslog_priority(eLogLvlXtra2));
	TEST_EQ(LOG_DEBUG, _priv::to_syslog_priority(100));  // Way out of range
})

TEST_FN(async_syslog, running_state, eMulUtContinueOnFail, {
	using Writer_t = AsyncQuedWriter<_priv::Str2Syslog, DroppingQuPolicy<100>>;
	Writer_t writer;

	TEST_TRUE(writer.running());

	writer.stop();

	TEST_TRUE(!writer.running());
})

}  // namespace log
}  // namespace mul
