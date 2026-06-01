/**
@file log.hpp

Mul C++ Logging.

The mul logging implementation uses *lots of* macros, which unfortunately
may cause name conflicts with other code.
Macros here are prefixed with either MLOG_ or MDBG_.

@todo: consider changing some macros to inline functions.

@ingroup mulLog

*/

#ifndef MUL_BASE_LOG_HPP_
#define MUL_BASE_LOG_HPP_

#include <concepts>
#include <cstdarg>
#include <format>
#include <functional>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>

#include "mul/base/defs.hpp"
#include "mul/base/log_common.h"
#include "mul/base/sio/buf_hrf.hpp"

// mulLogLvl_t & LogAttr are shared with C logging, defined in log_common.h.
// However, one may choose to have log.hpp self-contained without including
// log_common.h, so we define them here if not already defined.

#ifndef _MUL_BASE_LOG_LVL_DEFINED_

// Shared with C logging, defined in "mul/base/log_common.h"

/// Definition of log severity levels; same set of levels as syslog + 3 more
/// (VERBOSE ...).
typedef enum {
	eLogLvlAlways = 0,
	eLogLvlFatal = 0,  // emergency, fatal
	eLogLvlAlert,
	eLogLvlCritical,
	eLogLvlError,
	eLogLvlWarning,
	eLogLvlNotice,
	eLogLvlInfo,
	eLogLvlDbg,
	eLogLvlVerbose,
	eLogLvlXtra1,
	eLogLvlXtra2,  // 10
	eLogLvlLowest = eLogLvlXtra2  // 10
} mulLogLvl_t;

struct LogAttr {
	const char *psFile_;
	const char *psFn_;
	int nLine_;
	// log severity level.
	int nLvl_;

	LogAttr(const char *psFile, const char *psFn, int line, int lvl)
		: psFile_(psFile), psFn_(psFn), nLine_(line), nLvl_(lvl)
	{}
};
#endif

namespace mul {

namespace log {
/// Default log buffer size for doing C-style format logging.
//@todo: make this configurable via an option in a config file?
constexpr unsigned int C_LOG_BUF_SZ = 1024;
}  // namespace log

// class definitions {

/// Base class
class LogStrm {
public:
	typedef std::ostream OutStream_t;

	LogStrm() noexcept = default;

	virtual ~LogStrm() noexcept = default;

	/// Gets the output stream to write log to.
	virtual OutStream_t & operator()() = 0;

	// C-style format logging.
	template<unsigned int bufSz = log::C_LOG_BUF_SZ>
	void cfl(const char *fmt, ...)
	{
		char buf[bufSz];
		va_list args;
		va_start(args, fmt);
		int n = vsnprintf(buf, bufSz, fmt, args);
		va_end(args);
		if (n > 0) { (*this)() << buf; }
	}

	/// Log using std::format (C++20). Provides compile-time format string
	/// validation. Example:
	/// MLOG(logModule, eLogLvlInfo, .fmt("value: {}, name: {}", 42, "test"));
	template<class... Args>
	void fmt(std::format_string<Args...> fmtStr, Args&&... args) {
		(*this)() << std::format(fmtStr, std::forward<Args>(args)...);
	}

	/// Log using std::format with locale. Provides compile-time format string
	/// validation. Example: .fmt(loc, "value: {:L}", 1234567)
	template<class... Args>
	void fmt(const std::locale& loc, std::format_string<Args...> fmtStr,
			Args&&... args) {
		(*this)() << std::format(loc, fmtStr, std::forward<Args>(args)...);
	}

	/// Marks end of a log message.
	/// After this, the LogStrm pointer obtained via operator() shouldn't be
	/// used again.
	virtual void eol() {}
};

class LogModule;

/// Base logger class.
class Logger {
	/// Function to print a buffer, used by MLOG_buf-family of logging macros.
	sio::PrintBufFn_t *buf_print_fn_;
public:
	typedef LogStrm LogStrm_t;

	Logger(sio::PrintBufFn_t *buf_print_fn = sio::buf2ascii<>) noexcept
		: buf_print_fn_(buf_print_fn)
	{}

	virtual ~Logger() noexcept = default;

	/// Gets the LogStrm to do logging.
	virtual LogStrm *log_strm(const LogModule *mod, const LogAttr &attr) = 0;

	/// Returns the buffer print function.
	inline sio::PrintBufFn_t *buf_print_fn() const noexcept {
		return buf_print_fn_;
	}

	/// Sets buffer print function.
	inline void buf_print_fn(sio::PrintBufFn_t *fn) noexcept {
		buf_print_fn_ = fn;
	}

	/// Flushes buffered log messages.
	virtual void flush() {}
};

/// A dummy logger that doesn't actually log anything.
class NullLogger : public Logger {
	struct NullLogStrm : public LogStrm, public LogStrm::OutStream_t {
		// Initialize std::ostream base with nullptr to avoid undefined behavior.
		NullLogStrm() noexcept : LogStrm::OutStream_t(nullptr) {}
		virtual ~NullLogStrm() noexcept = default;

		LogStrm::OutStream_t & operator()() noexcept final { return *this; }
	};

	NullLogStrm nullOs_;

public:
	typedef NullLogStrm OutStream_t;

	explicit NullLogger() noexcept = default;
	virtual ~NullLogger() noexcept = default;

	NullLogStrm *log_strm(const LogModule *, const LogAttr &) noexcept final {
		return &nullOs_;
	}
};

namespace log {

/// Returns a shared_ptr to the global NullLogger.
/// Uses Meyers singleton that intentionally leaks to avoid static destruction
/// order fiasco with std::locale in libc++.
/// Returns a const reference to avoid creating new shared_ptr on each call.
inline const std::shared_ptr<Logger>& null_logger() noexcept {
	static const std::shared_ptr<Logger> spNullLogger{
		new NullLogger{}, Noop{}};
	return spNullLogger;
}

}

class LogModule {
	/// A short name of the module; tag function may use it to generate tags.
	const std::string_view name_;

	/// Description of the module.
	const std::string_view desp_;

	/// Log level (always-on).
	mulLogLvl_t logLvl_;

	/// Debug log level.
	mulLogLvl_t dbgLvl_;

	/// Always-on logger.
	std::shared_ptr<Logger> modLogger_;

	/// Debug mode only logger.
	std::shared_ptr<Logger> dbgLogger_;

public:
	LogModule(const std::string_view &name, const std::string_view &desp,
			mulLogLvl_t logLvl = eLogLvlError,
			mulLogLvl_t dbgLvl = eLogLvlDbg,
			std::shared_ptr<Logger> modLogger = log::null_logger(),
			std::shared_ptr<Logger> dbgLogger = log::null_logger()) noexcept
		: name_(name), desp_(desp), logLvl_(logLvl), dbgLvl_(dbgLvl),
			modLogger_(modLogger), dbgLogger_(dbgLogger)
	{}

	const std::string_view &name() const noexcept { return name_; }

	const std::string_view &desp() const noexcept { return desp_; }

	mulLogLvl_t log_lvl() const noexcept { return logLvl_; }

	mulLogLvl_t dbg_lvl() const noexcept { return dbgLvl_; }

	Logger *mod_logger() noexcept { return modLogger_.get(); }

	Logger *dbg_logger() noexcept { return dbgLogger_.get(); }

	void set_lvl(mulLogLvl_t logLvl, mulLogLvl_t dbgLvl) noexcept {
		logLvl_ = logLvl;
		dbgLvl_ = dbgLvl;
	}

	void set_logger(std::shared_ptr<Logger> aonLogger,
			std::shared_ptr<Logger> dbgLogger) noexcept {
		modLogger_ = aonLogger;
		dbgLogger_ = dbgLogger;
	}

	void set_aon_logger(std::shared_ptr<Logger> aonLogger) noexcept {
		modLogger_ = aonLogger;
	}

	void set_dbg_logger(std::shared_ptr<Logger> dbgLogger) noexcept {
		dbgLogger_ = dbgLogger;
	}

	NO_COPY_ASSIGN_MV(LogModule);
};

namespace log {

/// Log string writer.
///
/// @tparam Writer_t The type of the underlying writer. Must have a
/// write(const LogAttr&, std::string&&) method and a flush() method.
template <class Writer_t>
concept Writer_c = requires(Writer_t writer, const LogAttr &attr,
		std::string &&msg) {
	{ writer.write(attr, std::move(msg)) } -> std::same_as<void>;
	{ writer.flush() } -> std::same_as<void>;
};

/// Log tag generator.
///
/// @tparam Tagger The type of the tag generator. Must have an output_tag()
/// method compatible with logtag::Empty.
template <class Tagger>
concept Tagger_c = requires(Tagger &tagger, std::ostream &os,
		const LogModule *mod, const LogAttr &attr) {
	{ tagger.output_tag(os, mod, attr) } -> std::same_as<std::ostream&>;
};

}  // namespace log

// } class definitions

// Logging API

#define _MUL_BASE_INC_PRIV_LOG_
#include "_priv/_log.hpp"
#undef _MUL_BASE_INC_PRIV_LOG_

/// Test to see if logging is enabled for the given level of the given module.
#define MLOG_SHOULD(__pLogMod, __nLvl)  \
	(((__pLogMod)->log_lvl()) >= (int)(__nLvl))

/** Log a message.
@param __pLogMod: pointer to the log module
@param __nLvl: integer log level
@param ...: additional (message) arguments in stream output format
(e.g., '() << "result: " << nResult').

Note: __nLvl must be an integer literal between 0 and 10, or an enum log level
defined in mulLogLvl_t.
*/
#define MLOG(__pLogMod, __nLvl, ...)  \
MLOG_##__nLvl(__pLogMod, __VA_ARGS__)

/** Log a message if the given condition is true.

Note: the given __condition is evaluated first before anything else
(e.g., log level.
*/
#define MLOG_if(__condition, __pLogMod, __nLvl, ...)  \
do{ if (__condition) { MLOG_##__nLvl(__pLogMod, __VA_ARGS__); }} while(0)

/** Log a message.

Use this one if you must use a variable __nLvl instead of an integer literal.
Log message strings in this one can't be stripped out.
*/
#define MLOG_v(__pLogMod, __nLvl, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO_V(_pMod->mod_logger(), _pMod, _pMod->log_lvl(),  \
		__nLvl, __VA_ARGS__);  \
} while(0)

/// Log a message if the given __condition is true, with a log-level variable.
#define MLOG_if_v(__condition, __pLogMod, __nLvl, ...)  \
do { if ((__condition)) {  \
	auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO_V(_pMod->mod_logger(), _pMod, _pMod->log_lvl(),  \
		__nLvl, __VA_ARGS__);  \
}} while(0)

/** Log a buffer.

@param __pLogMod: pointer to the log module.
@param __nLvl: log level.
@param __pBuf: buffer to log.
@param __uLen: # of bytes to log.
@param ...: message that will be logged first using MLOG(), in stream output
format.
*/
#define MLOG_buf(__pLogMod, __nLvl, __pBuf, __uLen, ...)\
do { auto *_pMod = (__pLogMod);  \
	if (MLOG_SHOULD(_pMod, __nLvl)) { \
	_MUL_LOG_BUF_DO(_pMod->mod_logger(), _pMod, __nLvl,  \
			__pBuf, __uLen, __VA_ARGS__); \
}} while(0)

/// Log a buffer, where log level is provided as a variable.
/// @see MLOG_buf
#define MLOG_buf_v(__pLogMod, __nLvl, __pBuf, __uLen, ...)\
do { auto *_pMod = (__pLogMod);  \
	if (MLOG_SHOULD(_pMod, __nLvl)) { \
	_MUL_LOG_BUF_DO_V(_pMod->mod_logger(), _pMod, __nLvl,  \
			__pBuf, __uLen, __VA_ARGS__); \
}} while(0)


#define MLOG_flush(__pLogMod)  \
do { auto *_pMod = (__pLogMod); _pMod->mod_logger()->flush(); } while(0)


/** Define this (before the inclusion of this file) to strip out the log
statement and log message strings of log statements with log level
at or above this.

E.g., if MUL_LOG_STRIP_LVL is 7, then MLOG_x() will be stripped out
for x>=7.

This doesn't apply to MLOG_v() or MLOG_if_v() in which log level is supposed
to be passed in as a variable.

Borrowed this idea from a similar feature in Google Logging Library (glog).
http://google-glog.googlecode.com/svn/trunk/doc/glog.html
*/
#ifndef MUL_LOG_STRIP_LVL
#define MUL_LOG_STRIP_LVL 11
#endif

#if MUL_LOG_STRIP_LVL > 0
/// Log at level 0
#define MLOG_0(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 0, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_0(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 1
/// Log at level 1
#define MLOG_1(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 1, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_1(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 2
/// Log at level 2
#define MLOG_2(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 2, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_2(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 3
/// Log at level 3
#define MLOG_3(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 3, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_3(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 4
/// Log at level 4
#define MLOG_4(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 4, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_4(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 5
/// Log at level 5
#define MLOG_5(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 5, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_5(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 6
/// Log at level 6
#define MLOG_6(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 6, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_6(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 7
/// Log at level 7
#define MLOG_7(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 7, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_7(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 8
/// Log at level 8
#define MLOG_8(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 8, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_8(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 9
/// Log at level 9
#define MLOG_9(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 9, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_9(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 10
/// Log at level 10
#define MLOG_10(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->mod_logger(), _pMod, _pMod->log_lvl(), 10, __VA_ARGS__);  \
} while(0)
#else
#define MLOG_10(__pLogMod, ...) do{}while(0)
#endif

/// Log at the lowest level so it is always logged
/// (unless log level is set to MUL_DONT_LOG).
#define MLOG_ALWAYS   MLOG_0
/// Log at level eLogLvlFatal
#define MLOG_FATAL    MLOG_0
/// Log at level eLogLvlAlert
#define MLOG_ALERT    MLOG_1
/// Log at level eLogLvlCritical
#define MLOG_CRITICAL MLOG_2
/// Log at level eLogLvlError
#define MLOG_ERROR    MLOG_3
/// Log at level eLogLvlWarning
#define MLOG_WARNING  MLOG_4
/// Log at level eLogLvlNotice
#define MLOG_NOTICE   MLOG_5
/// Log at level eLogLvlInfo
#define MLOG_INFO     MLOG_6
/// Log at level eLogLvlDbg
#define MLOG_DBG      MLOG_7
/// Log at level eLogLvlVerbose
#define MLOG_VERBOSE  MLOG_8
/// Log at level eLogLvlXtra1
#define MLOG_XTRA_1   MLOG_9
/// Log at level eLogLvlXtra2
#define MLOG_XTRA_2   MLOG_10
/// Log at level eLogLvlLowest
#define MLOG_LOWEST   MLOG_10

// API for debug log: mu_dbg() and MDBG_XXX()
#ifdef DEBUG

/// Test to see if dbg log is enabled for the given level of the given module.
#define MDBG_SHOULD(__pLogMod, __nLvl)  \
	((int)((__pLogMod)->dbg_lvl()) >= (int)(__nLvl))

/** Log a debug message.
@param __pLogMod: pointer to the log module
@param __nLvl: integer log level
@param ...: additional (message) arguments in the same format as for printf().

Note: __nLvl must be an integer literal between 0 and 10, or a macro log level
defined in mulLogLvl_t.
*/
#define MDBG(__pLogMod, __nLvl, ...)  \
MDBG_##__nLvl(__pLogMod, __VA_ARGS__)

/** Log a message if the given condition is true.

Note: the given __condition is evaluated first before anything else
(e.g., log level.
*/
#define MDBG_if(__condition, __pLogMod, __nLvl, ...)  \
do{ if (__condition) { MDBG_##__nLvl(__pLogMod, __VA_ARGS__); }} while(0)

/** Log a message.

Use this one if you must use a variable __nLvl instead of an integer literal.
Log message strings in this one can't be stripped out.
*/
#define MDBG_v(__pLogMod, __nLvl, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO_V(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(),  \
		__nLvl, __VA_ARGS__);  \
} while(0)

/// Log a message if the given __condition is true, with a log-level variable.
#define MDBG_if_v(__condition, __pLogMod, __nLvl, ...)  \
do { if ((__condition)) {  \
	auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO_V(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(),  \
		__nLvl, __VA_ARGS__);  \
}} while(0)

/** Log a buffer.

@param __pLogMod: pointer to the log module.
@param __nLvl: log level.
@param __pBuf: buffer to log.
@param __uLen: # of bytes to log.
@param ...: message that will be logged first using MDBG(), in stream output
format.
*/
#define MDBG_buf(__pLogMod, __nLvl, __pBuf, __uLen, ...)  \
do { auto *_pMod = (__pLogMod);  \
	if (MDBG_SHOULD(_pMod, __nLvl)) { \
	_MUL_LOG_BUF_DO(_pMod->dbg_logger(), _pMod, __nLvl, __pBuf, __uLen,  \
			__VA_ARGS__); \
}} while(0)

#define MDBG_buf_v(__pLogMod, __nLvl, __pBuf, __uLen, ...)  \
do { auto *_pMod = (__pLogMod);  \
	if (MDBG_SHOULD(_pMod, __nLvl)) { \
	_MUL_LOG_BUF_DO_V(_pMod->dbg_logger(), _pMod, __nLvl, __pBuf, __uLen,  \
			__VA_ARGS__); \
}} while(0)

#define MDBG_flush(__pLogMod)  \
do { auto *_pMod = (__pLogMod); _pMod->dbg_logger()->flush(); } while(0)

#ifndef MUL_DBG_STRIP_LVL
#define MUL_DBG_STRIP_LVL 11
#endif

#if MUL_DBG_STRIP_LVL > 0
/// Log at level 0
#define MDBG_0(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 0, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_0(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 1
/// Log at level 1
#define MDBG_1(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 1, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_1(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 2
/// Log at level 2
#define MDBG_2(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 2, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_2(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 3
/// Log at level 3
#define MDBG_3(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 3, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_3(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 4
/// Log at level 4
#define MDBG_4(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 4, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_4(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 5
/// Log at level 5
#define MDBG_5(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 5, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_5(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 6
/// Log at level 6
#define MDBG_6(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 6, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_6(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 7
/// Log at level 7
#define MDBG_7(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 7, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_7(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 8
/// Log at level 8
#define MDBG_8(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 8, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_8(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 9
/// Log at level 9
#define MDBG_9(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 9, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_9(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 10
/// Log at level 10
#define MDBG_10(__pLogMod, ...)  \
do { auto *_pMod = (__pLogMod);  \
	_MUL_LOG_DO(_pMod->dbg_logger(), _pMod, _pMod->dbg_lvl(), 10, __VA_ARGS__);  \
} while(0)
#else
#define MDBG_10(__pLogMod, ...) do{}while(0)
#endif

#else  // Non-debug

#define MDBG_SHOULD(__pLogMod, __nLvl) 0

#define MDBG(...) do{}while(0)
#define MDBG_if(__condition, __pLogMod, __nLvl, ...) do{}while(0)
#define MDBG_v(__pLogMod, __nLvl, ...) do{}while(0)
#define MDBG_if_v(__condition, __pLogMod, __nLvl, ...) do{}while(0)
#define MDBG_buf(__pLogMod, __nLvl, __pBuf, __uLen, ...) do{}while(0)
#define MDBG_buf_v(__pLogMod, __nLvl, __pBuf, __uLen, ...) do{}while(0)
#define MDBG_flush(__pLogMod) do{}while(0)

#define MDBG_0(__pLogMod, ...)  do{}while(0)
#define MDBG_1(__pLogMod, ...)  do{}while(0)
#define MDBG_2(__pLogMod, ...)  do{}while(0)
#define MDBG_3(__pLogMod, ...)  do{}while(0)
#define MDBG_4(__pLogMod, ...)  do{}while(0)
#define MDBG_5(__pLogMod, ...)  do{}while(0)
#define MDBG_6(__pLogMod, ...)  do{}while(0)
#define MDBG_7(__pLogMod, ...)  do{}while(0)
#define MDBG_8(__pLogMod, ...)  do{}while(0)
#define MDBG_9(__pLogMod, ...)  do{}while(0)
#define MDBG_10(__pLogMod, ...) do{}while(0)

#endif

/// Log at the lowest level so it is always logged
/// (unless log level is set to MUL_DONT_LOG).
#define MDBG_ALWAYS   MDBG_0
/// Log at level eLogLvlFatal
#define MDBG_FATAL    MDBG_0
/// Log at level eLogLvlAlert
#define MDBG_ALERT    MDBG_1
/// Log at level eLogLvlCritical
#define MDBG_CRITICAL MDBG_2
/// Log at level eLogLvlError
#define MDBG_ERROR    MDBG_3
/// Log at level eLogLvlWarning
#define MDBG_WARNING  MDBG_4
/// Log at level eLogLvlNotice
#define MDBG_NOTICE   MDBG_5
/// Log at level eLogLvlInfo
#define MDBG_INFO     MDBG_6
/// Log at level eLogLvlDbg
#define MDBG_DBG      MDBG_7
/// Log at level eLogLvlVerbose
#define MDBG_VERBOSE  MDBG_8
/// Log at level eLogLvlXtra1
#define MDBG_XTRA_1   MDBG_9
/// Log at level eLogLvlXtra2
#define MDBG_XTRA_2   MDBG_10
/// Log at level eLogLvlLowest
#define MDBG_LOWEST   MDBG_10

// } debug-log

// Log to default application log module. {

#define MLOG_SHOULD_(__nLvl)   \
MLOG_SHOULD(&(::mul::log::dftAppLogMod), __nLvl)

#define MLOG_(...)  MLOG(&(::mul::log::dftAppLogMod), __VA_ARGS__)

#define MLOG_buf_(...)  \
MLOG_buf(&(::mul::log::dftAppLogMod), __VA_ARGS__)

#define MLOG_buf_v_(...)  \
MLOG_buf_v(&(::mul::log::dftAppLogMod), __VA_ARGS__)

#define MLOG_flush_()  MLOG_flush(&(::mul::log::dftAppLogMod))

#define MLOG_0_(...)  MLOG_0(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_1_(...)  MLOG_1(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_2_(...)  MLOG_2(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_3_(...)  MLOG_3(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_4_(...)  MLOG_4(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_5_(...)  MLOG_5(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_6_(...)  MLOG_6(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_7_(...)  MLOG_7(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_8_(...)  MLOG_8(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_9_(...)  MLOG_9(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MLOG_10_(...) MLOG_10(&(::mul::log::dftAppLogMod),__VA_ARGS__)

#define MLOG_ALWAYS_   MLOG_0_
#define MLOG_FATAL_    MLOG_0_
#define MLOG_ALERT_    MLOG_1_
#define MLOG_CRITICAL_ MLOG_2_
#define MLOG_ERROR_    MLOG_3_
#define MLOG_WARNING_  MLOG_4_
#define MLOG_NOTICE_   MLOG_5_
#define MLOG_INFO_     MLOG_6_
#define MLOG_DBG_      MLOG_7_
#define MLOG_VERBOSE_  MLOG_8_
#define MLOG_XTRA_1_   MLOG_9_
#define MLOG_XTRA_2_   MLOG_10_
#define MLOG_LOWEST_   MLOG_10_

#define MDBG_SHOULD_(__nLvl)  \
MDBG_SHOULD(&(::mul::log::dftAppLogMod), __nLvl)

#define MDBG_(...) MDBG(&(::mul::log::dftAppLogMod), __VA_ARGS__)

#define MDBG_buf_(...)  \
MDBG_buf(&(::mul::log::dftAppLogMod), __VA_ARGS__)

#define MDBG_buf_v_(...)  \
MDBG_buf_v(&(::mul::log::dftAppLogMod), __VA_ARGS__)

#define MDBG_flush_()  MDBG_flush(&(::mul::log::dftAppLogMod))

#define MDBG_0_(...)  MDBG_0(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_1_(...)  MDBG_1(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_2_(...)  MDBG_2(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_3_(...)  MDBG_3(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_4_(...)  MDBG_4(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_5_(...)  MDBG_5(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_6_(...)  MDBG_6(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_7_(...)  MDBG_7(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_8_(...)  MDBG_8(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_9_(...)  MDBG_9(&(::mul::log::dftAppLogMod), __VA_ARGS__)
#define MDBG_10_(...) MDBG_10(&(::mul::log::dftAppLogMod),__VA_ARGS__)

#define MDBG_ALWAYS_   MDBG_0_
#define MDBG_FATAL_    MDBG_0_
#define MDBG_ALERT_    MDBG_1_
#define MDBG_CRITICAL_ MDBG_2_
#define MDBG_ERROR_    MDBG_3_
#define MDBG_WARNING_  MDBG_4_
#define MDBG_NOTICE_   MDBG_5_
#define MDBG_INFO_     MDBG_6_
#define MDBG_DBG_      MDBG_7_
#define MDBG_VERBOSE_  MDBG_8_
#define MDBG_XTRA_1_   MDBG_9_
#define MDBG_XTRA_2_   MDBG_10_
#define MDBG_LOWEST_   MDBG_10_

// } Log to default application log module.

// end of logging "API's"

// global variables {

namespace log {

/// Returns the null log module which blackholes everything.
inline LogModule *logmod_null(void) noexcept
{ return &nullLogMod; }

/// Returns the default application-wide log module.
inline LogModule *mod_(void) noexcept
{ return &dftAppLogMod; }

}  // namespace log

// } global variables

namespace logtag {

// Tagger: tag generator.

// A logger may prefix log messages with tags to identify where the log
// is produced and/or to include other information.

// @todo: some old code of supporting io-manipulator style tag output is kept
// for reference. Consider removing them later.

/// A tagger that "outputs" tags that are empty.
struct Empty {
	struct _Tag {};

	using Tag_t = _Tag;

	/// Supports io-manipulator style via operator ().
	Tag_t operator () (const LogModule *mod, const LogAttr &attr) const {
		return _Tag();
	}

	explicit Empty() noexcept = default;

	/// Logger invokes this to output log tag.
	std::ostream &output_tag(std::ostream &os,
			const LogModule *mod, const LogAttr &attr) const noexcept
	{ return os; }
};

inline std::ostream& operator << (
		std::ostream &os, const ::mul::logtag::Empty::_Tag &) noexcept
{ return os; }

// } Tag generator

}  // namespace logtag

}  // namespace mul


#endif  // MUL_BASE_LOG_HPP_
