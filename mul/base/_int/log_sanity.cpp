/*
@file log_sanity.cpp

*/

#include "mul/base/_int/log.hpp"
#include "mul/base/kpp_main.h"
#include "mul/base/log/sync_os.hpp"
#include "mul/base/log/tagger.hpp"
#include "mul/base/xio.h"

KPP_MAIN({
	auto l2c = std::make_shared<
			mul::log::SyncOs<mul::logtag::FileLine<>>>(std::cout, ": ");
	auto l2d = std::make_shared<
			mul::log::SyncOs<mul::logtag::NameLvl<>>>(std::cout, ": ");
	mul::log::_mod()->set_logger(l2c, l2d);
	mul::log::_mod()->set_lvl(eLogLvlLowest, eLogLvlLowest);

	int nx = 380;
	_MLOG(eLogLvlDbg, () << "mul-log " << "ok " << nx++);
	_MLOG(eLogLvlInfo, () << "mul-log " << "ok " << nx++);
	_MLOG_INFO(() << "mul-log " << "ok " << nx++);
	_MLOG_VERBOSE(() << "mul-log " << "ok " << nx++);
	_MLOG_0(() << "mul-log " << "ok " << nx++);
	_MLOG_1(() << "mul-log " << "ok " << nx++);
	_MLOG_2(() << "mul-log " << "ok " << nx++);
	_MLOG_3(.cfl("mul-log %s %d", "ok", nx++));
	_MLOG_4(() << "mul-log " << "ok " << nx++);
	_MLOG_5(() << "mul-log " << "ok " << nx++);
	_MLOG_6(() << "mul-log " << "ok " << nx++);
	_MLOG_7(.cfl("mul-log %s %d", "ok", nx++));
	_MLOG_8(() << "mul-log " << "ok " << nx++);
	_MLOG_9(() << "mul-log " << "ok " << nx++);

	_MLOG_buf(eLogLvlDbg, &nx, 39, .cfl("mul-log test buffer: %s %d", "another", 97));
	int lvl = 6;
	_MLOG_buf_v(lvl, &nx, 27, () << "mul-log buffer " << "ok " << nx++);

	_MLOG_flush();

	_MDBG(eLogLvlDbg, () << "mul-log " << "ok " << nx++);
	_MDBG(eLogLvlInfo, () << "mul-log " << "ok " << nx++);
	_MDBG_INFO(() << "mul-log " << "ok " << nx++);
	_MDBG_VERBOSE(() << "mul-log " << "ok " << nx++);
	_MDBG_0(() << "mul-log " << "ok " << nx++);
	_MDBG_1(.cfl("mul-log %s %d", "ok", nx++));
	_MDBG_2(() << "mul-log " << "ok " << nx++);
	_MDBG_3(() << "mul-log " << "ok " << nx++);
	_MDBG_4(() << "mul-log " << "ok " << nx++);
	_MDBG_5(() << "mul-log " << "ok " << nx++);
	_MDBG_6(.cfl("mul-log %s %d", "ok", nx++));
	_MDBG_7(() << "mul-log " << "ok " << nx++);
	_MDBG_8(() << "mul-log " << "ok " << nx++);
	_MDBG_9(() << "mul-log " << "ok " << nx++);
	_MDBG_10(() << "mul-log " << "ok " << nx++);

	_MDBG_buf(eLogLvlDbg, &nx, 39, .cfl("mul-log test buffer: %s %d", "another", 97));
	_MDBG_buf_v(lvl, &nx, 26, () << "mul-log test buffer");

	_MDBG_flush();
	MUL_PRINTF("\n");
})
