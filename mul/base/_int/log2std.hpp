/**
@file log2std.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE__INT_LOG2STD_HPP_
#define MUL_BASE__INT_LOG2STD_HPP_

#include "mul/base/_int/log.hpp"
#include "mul/base/log/sync_os.hpp"
#include "mul/base/log/tagger.hpp"

namespace mul {
namespace log {

/// Sets loggers and log levels for internal logging.
inline void set_int_log2std(mulLogLvl_t logLvl = eLogLvlLowest,
		mulLogLvl_t dbgLvl = eLogLvlLowest)
{
	auto l2c = std::make_shared<
			mul::log::SyncOs<mul::logtag::FileLine<>>>(std::cout, ": ");
	auto l2d = std::make_shared<
			mul::log::SyncOs<mul::logtag::FileLine<>>>(std::cerr, ": ");
	mul::log::_mod()->set_logger(l2c, l2d);
	mul::log::_mod()->set_lvl(logLvl, dbgLvl);
}

/// Sets loggers and log levels for default logging.
inline void set_dft_log2std(mulLogLvl_t logLvl = eLogLvlLowest,
		mulLogLvl_t dbgLvl = eLogLvlLowest)
{
	auto l2c = std::make_shared<
			mul::log::SyncOs<mul::logtag::FileLine<>>>(std::cout, ": ");
	auto l2d = std::make_shared<
			mul::log::SyncOs<mul::logtag::FileLine<>>>(std::cerr, ": ");
	mul::log::mod_()->set_logger(l2c, l2d);
	mul::log::mod_()->set_lvl(logLvl, dbgLvl);
}

}  // namespace log
}  // namespace mul

#endif  // MUL_BASE__INT_LOG2STD_HPP_
