/**
@file log.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE__INT_LOG_HPP_
#define MUL_BASE__INT_LOG_HPP_

#include <memory>

#include "mul/base/log.hpp"

namespace mul {
namespace log {

inline GLOBAL_VAR LogModule _g_dftMulLogMod{"MUL", "default mul log module"};

/// Returns the default log module for mul.
inline LogModule *_mod(void)
{ return &_g_dftMulLogMod; }

inline std::shared_ptr<LogModule> _mod_sp(void)
{
	return std::shared_ptr<LogModule>{
			&_g_dftMulLogMod, mul::fn::noop_tptr<LogModule>};
}

}  // namespace log
}  // namespace mul


// Log to default mul internal module. {

#define _MLOG_SHOULD(__nLvl)   \
MLOG_SHOULD(&(::mul::log::_g_dftMulLogMod), __nLvl)

#define _MLOG(...)  MLOG(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)

#define _MLOG_buf(...)  \
MLOG_buf(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)

#define _MLOG_buf_v(...)  \
MLOG_buf_v(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)

#define _MLOG_flush()  MLOG_flush(&(::mul::log::_g_dftMulLogMod))

#define _MLOG_0(...)  MLOG_0(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_1(...)  MLOG_1(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_2(...)  MLOG_2(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_3(...)  MLOG_3(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_4(...)  MLOG_4(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_5(...)  MLOG_5(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_6(...)  MLOG_6(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_7(...)  MLOG_7(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_8(...)  MLOG_8(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_9(...)  MLOG_9(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MLOG_10(...) MLOG_10(&(::mul::log::_g_dftMulLogMod),__VA_ARGS__)

#define _MLOG_ALWAYS   _MLOG_0
#define _MLOG_FATAL    _MLOG_0
#define _MLOG_ALERT    _MLOG_1
#define _MLOG_CRITICAL _MLOG_2
#define _MLOG_ERROR    _MLOG_3
#define _MLOG_ERR      _MLOG_3
#define _MLOG_WARNING  _MLOG_4
#define _MLOG_NOTICE   _MLOG_5
#define _MLOG_INFO     _MLOG_6
#define _MLOG_DBG      _MLOG_7
#define _MLOG_VERBOSE  _MLOG_8
#define _MLOG_XTRA_1   _MLOG_9
#define _MLOG_XTRA_2   _MLOG_10
#define _MLOG_LOWEST   _MLOG_10

#define _MDBG_SHOULD(__nLvl)  \
MDBG_SHOULD(&(::mul::log::_g_dftMulLogMod), __nLvl)

#define _MDBG(...) MDBG(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)

#define _MDBG_buf(...)  \
MDBG_buf(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)

#define _MDBG_buf_v(...)  \
MDBG_buf_v(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)

#define _MDBG_flush()  MDBG_flush(&(::mul::log::_g_dftMulLogMod))

#define _MDBG_0(...)  MDBG_0(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_1(...)  MDBG_1(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_2(...)  MDBG_2(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_3(...)  MDBG_3(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_4(...)  MDBG_4(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_5(...)  MDBG_5(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_6(...)  MDBG_6(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_7(...)  MDBG_7(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_8(...)  MDBG_8(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_9(...)  MDBG_9(&(::mul::log::_g_dftMulLogMod), __VA_ARGS__)
#define _MDBG_10(...) MDBG_10(&(::mul::log::_g_dftMulLogMod),__VA_ARGS__)

#define _MDBG_ALWAYS   _MDBG_0
#define _MDBG_FATAL    _MDBG_0
#define _MDBG_ALERT    _MDBG_1
#define _MDBG_CRITICAL _MDBG_2
#define _MDBG_ERROR    _MDBG_3
#define _MDBG_WARNING  _MDBG_4
#define _MDBG_NOTICE   _MDBG_5
#define _MDBG_INFO     _MDBG_6
#define _MDBG_DBG      _MDBG_7
#define _MDBG_VERBOSE  _MDBG_8
#define _MDBG_XTRA_1   _MDBG_9
#define _MDBG_XTRA_2   _MDBG_10
#define _MDBG_LOWEST   _MDBG_10

// } Log to default mul internal module.

#endif  // MUL_BASE__INT_LOG_HPP_
