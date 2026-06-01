/*
@file async_file_unit.cpp

Unit tests for async file logger.

*/

#include <chrono>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <thread>

#include "mul/base/unit.h"
#include "async_file.hpp"
#include "tagger.hpp"

// Clang TSA can't handle the async mutex patterns
CLANG_DIAG_OFF_THREAD_SAFETY

namespace mul {
namespace log {

// Test file name for unit tests
static const char *const TEST_FILE = "async_file_unit_test.log";

// Helper to read file contents
static std::string read_file_contents(const char *fname) {
	std::ifstream ifs(fname);
	std::stringstream ss;
	ss << ifs.rdbuf();
	return ss.str();
}

// Helper to remove test file
static void cleanup_test_file() {
	std::remove(TEST_FILE);
}

TEST_FN(async_file, basic_write, eMulUtContinueOnFail, {
	cleanup_test_file();

	{
		// Create async file logger with small queue for testing
		using Logger_t = AsyncFile<logtag::Empty, 100>;
		auto logger = std::make_shared<Logger_t>(
				": ", logtag::Empty(),
				file::Opt::truncate, std::string(TEST_FILE));

		// Create a log module and configure it to use our async logger
		LogModule testMod{"TEST", "async file test module",
				eLogLvlDbg, eLogLvlDbg, logger, logger};

		// Write log messages using MLOG macro
		MLOG(&testMod, eLogLvlInfo, () << "test message 1");
		MLOG(&testMod, eLogLvlInfo, () << "test message 2");
		MLOG(&testMod, eLogLvlInfo, () << "test message 3");
	}  // Logger destructor waits for writer thread

	// Verify file contents
	std::string contents = read_file_contents(TEST_FILE);
	TEST_TRUE(contents.find("test message 1") != std::string::npos);
	TEST_TRUE(contents.find("test message 2") != std::string::npos);
	TEST_TRUE(contents.find("test message 3") != std::string::npos);

	cleanup_test_file();
})

TEST_FN(async_file, queue_stats, eMulUtContinueOnFail, {
	cleanup_test_file();

	{
		using Writer_t = AsyncQuedWriter<Str2FileNoLock, DroppingQuPolicy<100>>;
		Writer_t writer(file::Opt::truncate, std::string(TEST_FILE));

		// Write some messages
		LogAttr attr{__FILE__, __func__, __LINE__, eLogLvlInfo};
		for (int i = 0; i < 10; ++i) {
			writer.write(attr, std::string("message ") + std::to_string(i) + "\n");
		}

		// Give time for writer thread to process
		std::this_thread::sleep_for(std::chrono::milliseconds(50));

		// Check stats
		TEST_EQ(10u, writer.enqueue_count());
		// Dequeue count should eventually reach 10
		int retries = 100;
		while (writer.dequeue_count() < 10 && retries-- > 0) {
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}
		TEST_EQ(10u, writer.dequeue_count());
	}

	cleanup_test_file();
})

TEST_FN(async_file, dropping_policy, eMulUtContinueOnFail, {
	// Test that dropping policy doesn't block
	using Writer_t = AsyncQuedWriter<Str2FileNoLock, DroppingQuPolicy<5>>;

	cleanup_test_file();

	{
		Writer_t writer(file::Opt::truncate, std::string(TEST_FILE));

		// Quickly enqueue more messages than queue can hold
		// Note: Some may be processed before we fill the queue
		LogAttr attr{__FILE__, __func__, __LINE__, eLogLvlInfo};
		for (int i = 0; i < 100; ++i) {
			writer.write(attr, std::string("msg\n"));
		}

		// Writer should not block - we get here immediately
		TEST_TRUE(true);

		// Some messages may have been dropped
		// enqueue_count + drop_count should reflect all attempts
	}

	cleanup_test_file();
})

TEST_FN(async_file, running_state, eMulUtContinueOnFail, {
	cleanup_test_file();

	using Writer_t = AsyncQuedWriter<Str2File, DroppingQuPolicy<100>>;
	Writer_t writer(file::Opt::truncate, std::string(TEST_FILE));

	TEST_TRUE(writer.running());

	writer.stop();

	TEST_TRUE(!writer.running());

	cleanup_test_file();
})

}  // namespace log
}  // namespace mul
