/*
@file log4c_unit.cpp

*/

#include "mul/base/log/sync_os.hpp"
#include "mul/base/log/tagger.hpp"
#include "mul/base/log4c.hpp"
#include "mul/base/unit.h"

using namespace mul::log;

static int test(mul::Logger &lg, std::stringstream &ss)
{
	TEST_START(eMulUtFollowGlobalOnFail);

	mul::log::mod_()->set_logger(std::shared_ptr<mul::Logger>{&lg, mul::Noop{}},
			std::shared_ptr<mul::Logger>{&lg, mul::Noop{}});
	mul::log::mod_()->set_lvl(eLogLvlDbg, eLogLvlDbg);

	mul_logmod_set_lvl(MUL_LOG_MOD(), eLogLvlDbg, eLogLvlDbg);
	l4c_connect_logmod(MUL_LOG_MOD(), mul::log::mod_());
	l4c_setup(MUL_LOGGER_DEFAULT(), &lg);

	mul_log_(eLogLvlInfo, "msg only");
	int nx = 101;
	mul_log_(eLogLvlInfo, "just a test: %d", nx++);
	//printf("%s", ss.str().c_str());
	TEST_STR_EQ("MUL:6: just a test: 101\n", ss.str().c_str());

	ss.str("");
	mul_log_(eLogLvlError,
			"an error, code: %d; message: %s", -345, "important!");
	//printf("%s", ss.str().c_str());
	TEST_STR_EQ("MUL:3: an error, code: -345; message: important!\n",
			ss.str().c_str());

	ss.str("");
	mul_log_(eLogLvlVerbose, "shouldn't see me");
	TEST_STR_EQ("", ss.str().c_str());

	TEST_END();
}

TEST_RUNNER(run_test, false, true, false,
	std::stringstream ss;
	mul::log::SyncOs<mul::logtag::NameLvl<>> lg{ss, ": "};
	RUN_TEST_FN(test, lg, ss);

	mul::log::SyncOsMx<mul::logtag::NameLvl<>> lg2{ss, ": "};
	ss.str("");
	RUN_TEST_FN(test, lg2, ss);

	mul::log::SyncOsBuf<mul::logtag::NameLvl<>> lg3{": ",
			mul::logtag::NameLvl{}, std::ref(ss)};
	ss.str("");
	RUN_TEST_FN(test, lg3, ss);

	mul::log::SyncOsBufMx<mul::logtag::NameLvl<>> lg4{": ",
			mul::logtag::NameLvl{}, std::ref(ss)};
	ss.str("");
	RUN_TEST_FN(test, lg4, ss);

	ss.str("");
	mul_log_buf_(eLogLvlInfo, (void*)&lg, 39, "test buffer");
	std::cout << ss.str();
)

MCU_ADD_CUSTOM_RUNNER(run_test);
