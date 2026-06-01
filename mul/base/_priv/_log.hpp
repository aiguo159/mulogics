/**
@file _log.hpp

@ingroup mulLog

*/

#ifndef MUL_BASE__PRIV__LOG_HPP_
#define MUL_BASE__PRIV__LOG_HPP_

// included in log.hpp within namespace mul.
#ifndef _MUL_BASE_INC_PRIV_LOG_
#error "This header file is for inclusion in log.hpp, "  \
		"must not be used outside of that."
#endif

#ifdef MUL_LOG_ENABLE_EXCP
#else
#endif

namespace log {

inline GLOBAL_VAR LogModule dftAppLogMod
		{"APP", "default application log module"};

inline GLOBAL_VAR LogModule nullLogMod
		{"NIL", "null log module that ignores all logs"};

}  // namespace log

#define _MUL_LOG_DO(__pLogger, __pLogMod, __logLvl, __nLvl, ...)  \
do {  \
	if (static_cast<int>((__logLvl)) >= static_cast<int>(__nLvl)) { \
		static const ::mul::LogAttr logAttr{  \
				__FILE__, __func__, __LINE__, __nLvl};  \
		::mul::LogStrm *mls = (__pLogger)->log_strm((__pLogMod), logAttr);  \
		(*mls) __VA_ARGS__; mls->eol();  \
	}  \
} while (0)


#define _MUL_LOG_DO_V(__pLogger, __pLogMod, __logLvl, __nLvl, ...)  \
do {  \
	if (static_cast<int>((__logLvl)) >= static_cast<int>(__nLvl)) { \
		const ::mul::LogAttr logAttr{__FILE__, __func__, __LINE__, __nLvl};  \
		::mul::LogStrm *mls = (__pLogger)->log_strm((__pLogMod), logAttr);  \
		(*mls) __VA_ARGS__; mls->eol();  \
	}  \
} while (0)

#define _MUL_LOG_BUF_DO(__pLogger, __pLogMod, __nLvl, __pBuf, __uLen, ...)  \
do {  \
	static const ::mul::LogAttr logAttr{  \
			__FILE__, __func__, __LINE__, __nLvl};  \
	::mul::LogStrm *mls = (__pLogger)->log_strm((__pLogMod), logAttr);  \
	(*mls) __VA_ARGS__; (*mls)() << "\n";  \
	(__pLogger)->buf_print_fn()((*mls)(), __pBuf, __uLen);\
	mls->eol();  \
} while(0)

#define _MUL_LOG_BUF_DO_V(__pLogger, __pLogMod, __nLvl, __pBuf, __uLen, ...)  \
do {  \
	const ::mul::LogAttr logAttr{__FILE__, __func__, __LINE__, __nLvl};  \
	::mul::LogStrm *mls = (__pLogger)->log_strm((__pLogMod), logAttr);  \
	(*mls) __VA_ARGS__; (*mls)() << "\n";  \
	(__pLogger)->buf_print_fn()((*mls)(), __pBuf, __uLen);\
	mls->eol();  \
} while(0)

#define MLOG_eLogLvlAlways    MLOG_ALWAYS
#define MLOG_eLogLvlFatal     MLOG_FATAL
#define MLOG_eLogLvlAlert     MLOG_ALERT
#define MLOG_eLogLvlCritical  MLOG_CRITICAL
#define MLOG_eLogLvlError     MLOG_ERROR
#define MLOG_eLogLvlWarning   MLOG_WARNING
#define MLOG_eLogLvlNotice    MLOG_NOTICE
#define MLOG_eLogLvlInfo      MLOG_INFO
#define MLOG_eLogLvlDbg       MLOG_DBG
#define MLOG_eLogLvlVerbose   MLOG_VERBOSE
#define MLOG_eLogLvlXtra1     MLOG_XTRA_1
#define MLOG_eLogLvlXtra2     MLOG_XTRA_2
#define MLOG_eLogLvlLowest    MLOG_LOWEST

#define MDBG_eLogLvlAlways    MDBG_ALWAYS
#define MDBG_eLogLvlFatal     MDBG_FATAL
#define MDBG_eLogLvlAlert     MDBG_ALERT
#define MDBG_eLogLvlCritical  MDBG_CRITICAL
#define MDBG_eLogLvlError     MDBG_ERROR
#define MDBG_eLogLvlWarning   MDBG_WARNING
#define MDBG_eLogLvlNotice    MDBG_NOTICE
#define MDBG_eLogLvlInfo      MDBG_INFO
#define MDBG_eLogLvlDbg       MDBG_DBG
#define MDBG_eLogLvlVerbose   MDBG_VERBOSE
#define MDBG_eLogLvlXtra1     MDBG_XTRA_1
#define MDBG_eLogLvlXtra2     MDBG_XTRA_2
#define MDBG_eLogLvlLowest    MDBG_LOWEST

#endif  // MUL_BASE__PRIV__LOG_HPP_
