/*
@file to_syslog_hpp_sanity.cpp

*/

#include "mul/base/log/tagger.hpp"
#include "mul/base/log/to_syslog.hpp"

int main()
{
	mul::log::to_syslog_init("TEST");
	mul::log::ToSyslog<mul::logtag::FileLine<>> l2c{
			": ", mul::logtag::FileLine()};
	mul::log::ToSyslog<mul::logtag::NameLvl<>> l2d{
			": ", mul::logtag::NameLvl<>()};
	mul::log::mod_()->set_logger(std::shared_ptr<mul::Logger>{&l2c, mul::Noop{}},
			std::shared_ptr<mul::Logger>{&l2d, mul::Noop{}});
	mul::log::mod_()->set_lvl(eLogLvlDbg, eLogLvlDbg);

	MLOG_(eLogLvlInfo, () << "ok " << 123 << ": test");

	mul::LogModule *logMod = mul::log::mod_();
	MLOG(logMod, eLogLvlInfo, .cfl("printf-like log() works! %d", 92));

	int nx = 101;
	MLOG(logMod, eLogLvlCritical, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlError, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlWarning, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlNotice, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlInfo, .cfl<64>("just a test: %d", nx++));
	MLOG(logMod, eLogLvlDbg, () << "just a test: " << nx++);
	MLOG(logMod, eLogLvlVerbose, () << "a message of verbose priority: " << nx++);
	MLOG(logMod, eLogLvlXtra1, () << "a message of X1 priority: " << nx++);
	MLOG(logMod, eLogLvlXtra2, () << "a message of X2 priority: " << nx++);
	MLOG(logMod, eLogLvlLowest, () << "a message of lowest priority: " << nx++);

	const char sBuf[] = "something";
	MLOG_buf(mul::log::mod_(), eLogLvlInfo, sBuf, 39, () << "test buffer");

	mul::log::mod_()->set_lvl(eLogLvlLowest, eLogLvlLowest);
	MLOG(logMod, eLogLvlLowest, () << "a message of lowest priority: " << nx++);

	return 0;
}
