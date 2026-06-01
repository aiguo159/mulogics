/**
@file passert.hpp

@brief C++ programmable assertions with runtime-configurable behavior.

Three types of assert:
- MUL_CASSERT / MUL_CASSERT_MSG: compile-time assert (static_assert).
- MUL_RASSERT / MUL_RASSERT_MSG: runtime assert; present in all builds.
- MUL_DASSERT / MUL_DASSERT_MSG: debug assert; present only when DEBUG is
  defined (i.e., debug build; absent in optimized builds).

Additionally:
- MUL_PROG_ERR: program error — always logs; aborts in debug by default.

### Customizing behavior at runtime

Configure the logger before any assertion fires:

	mul::passert_set_logger(a, p)      — set assert/prog-error loggers
	mul::passert_set_assert_logger(a) — set assert logger only
	mul::passert_set_prog_err_logger(p) — set prog-error logger only
	mul::passert_use_stderr_logger()               — log to stderr (default)
	mul::passert_use_stderr_logger_no_file_info()  — stderr, no file/line
	mul::passert_use_console_logger()              — log to stdout
	mul::passert_use_console_logger_no_file_info() — stdout, no file/line
	mul::passert_use_noop_logger()                 — silence all output

The AssertLogger / ProgErrLogger types are function pointers. Loggers
must remain permanently available for the lifetime of the process.
Passing nullptr selects an internal no-op logger for that event.

### Customizing behavior at compile time

Define any of the following *before* including this header.  Because the macro
definitions live outside the include guard the header may also be re-included
after changing a define to alter behavior within a single translation unit.

    MUL_ON_ASSERT_FAIL()    — expression executed after assert is logged.
                              Default: std::abort().
    MUL_ON_PROG_ERR()       — expression executed after prog-error is logged.
                              Default: std::abort() in DEBUG, no-op otherwise.
    MUL_DISABLE_RASSERT     — makes MUL_RASSERT / MUL_RASSERT_MSG no-ops.
    MUL_DISABLE_DASSERT     — makes MUL_DASSERT / MUL_DASSERT_MSG no-ops.
    MUL_DISABLE_PROG_ERR    — makes MUL_PROG_ERR a no-op.

### Message format (std::format style)

The _MSG variants and MUL_PROG_ERR accept a compile-time format string
followed by arguments, exactly like std::format:

    MUL_RASSERT_MSG(ptr != nullptr, "null pointer for id={}", id);
    MUL_PROG_ERR("unexpected state: value={}, expected={}", v, expected);

The format string is checked at compile time via std::format_string.

@note Runtime loggers are stored in per-logger atomic slots and default to
	stderr loggers.

@ingroup mulBase
*/

#ifndef MUL_BASE_PASSERT_HPP_
#define MUL_BASE_PASSERT_HPP_

#include <cstdio>
#include <cstdlib>
#include <atomic>
#include <format>
#include <string_view>
#include <utility>

namespace mul {

// ============================================================================
// Logger types
// ============================================================================

/// Called when an assertion fails.
///
/// @param expr  Stringified assertion condition.
/// @param fn    Name of the enclosing function.
/// @param file  Source file path.
/// @param line  Source line number.
/// @param msg   Optional additional message; empty when no message was given.
using AssertLogger = void (*) (
	std::string_view expr, std::string_view fn,
	std::string_view file, int line, std::string_view msg);

/// Called when MUL_PROG_ERR fires.
///
/// @param fn    Name of the enclosing function.
/// @param file  Source file path.
/// @param line  Source line number.
/// @param msg   Formatted error message.
using ProgErrLogger = void (*) (
	std::string_view fn, std::string_view file,
	int line, std::string_view msg);

// ============================================================================
// Logger
// ============================================================================

/// Replace both active loggers.
inline void passert_set_logger(AssertLogger onAssert,
		ProgErrLogger onProgErr);

/// Replace only assertion logger.
inline void passert_set_assert_logger(AssertLogger onAssert);

/// Replace only program-error logger.
inline void passert_set_prog_err_logger(ProgErrLogger onProgErr);

/// Use a logger that writes to stderr (this is the default).
/// @warning Includes function, source file path, and line number in output.
///   This may disclose internal implementation details in production logs.
inline void passert_use_stderr_logger();

/// Use a logger that writes to stdout.
/// @warning Includes function, source file path, and line number in output.
///   This may disclose internal implementation details in production logs.
inline void passert_use_console_logger();

/// Use a logger that writes to stderr without file/line metadata.
inline void passert_use_stderr_logger_no_file_info();

/// Use a logger that writes to stdout without file/line metadata.
inline void passert_use_console_logger_no_file_info();

/// Silence all assertion and prog-error output.
inline void passert_use_noop_logger();

// ============================================================================
// Implementation detail — not for direct use
// ============================================================================

namespace impl {

inline void io_assert_logger(FILE *out,
		std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	if (msg.empty()) {
		std::fprintf(out,
				"assertion failed (%.*s) in %.*s() @%.*s#%d\n",
				(int)expr.size(), expr.data(),
				(int)fn.size(), fn.data(),
				(int)file.size(), file.data(), line);
	} else {
		std::fprintf(out,
				"assertion failed (%.*s) in %.*s() @%.*s#%d: %.*s\n",
				(int)expr.size(), expr.data(),
				(int)fn.size(), fn.data(),
				(int)file.size(), file.data(), line,
				(int)msg.size(), msg.data());
	}
}

inline void io_assert_logger_no_file_info(FILE *out,
		std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	(void)file;
	(void)line;
	if (msg.empty()) {
		std::fprintf(out,
				"assertion failed (%.*s) in %.*s()\n",
				(int)expr.size(), expr.data(),
				(int)fn.size(), fn.data());
	} else {
		std::fprintf(out,
				"assertion failed (%.*s) in %.*s(): %.*s\n",
				(int)expr.size(), expr.data(),
				(int)fn.size(), fn.data(),
				(int)msg.size(), msg.data());
	}
}

inline void io_prog_err_logger(FILE *out,
		std::string_view fn, std::string_view file,
		int line, std::string_view msg)
{
	if (msg.empty()) {
		std::fprintf(out,
				"Internal error in %.*s() @%.*s#%d\n",
				(int)fn.size(), fn.data(),
				(int)file.size(), file.data(), line);
	} else {
		std::fprintf(out,
				"Internal error in %.*s() @%.*s#%d: %.*s\n",
				(int)fn.size(), fn.data(),
				(int)file.size(), file.data(), line,
				(int)msg.size(), msg.data());
	}
}

inline void io_prog_err_logger_no_file_info(FILE *out,
		std::string_view fn, std::string_view file,
		int line, std::string_view msg)
{
	(void)file;
	(void)line;
	if (msg.empty()) {
		std::fprintf(out,
				"Internal error in %.*s()\n",
				(int)fn.size(), fn.data());
	} else {
		std::fprintf(out,
				"Internal error in %.*s(): %.*s\n",
				(int)fn.size(), fn.data(),
				(int)msg.size(), msg.data());
	}
}

inline void stderr_assert_logger(std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	io_assert_logger(stderr, expr, fn, file, line, msg);
}

inline void stderr_prog_err_logger(std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	io_prog_err_logger(stderr, fn, file, line, msg);
}

inline void stderr_assert_logger_no_file_info(
		std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	io_assert_logger_no_file_info(stderr, expr, fn, file, line, msg);
}

inline void stderr_prog_err_logger_no_file_info(
		std::string_view fn, std::string_view file, int line,
		std::string_view msg)
{
	io_prog_err_logger_no_file_info(stderr, fn, file, line, msg);
}

inline void console_assert_logger(std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	io_assert_logger(stdout, expr, fn, file, line, msg);
}

inline void console_prog_err_logger(std::string_view fn, std::string_view file,
		int line, std::string_view msg)
{
	io_prog_err_logger(stdout, fn, file, line, msg);
}

inline void console_assert_logger_no_file_info(
		std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	io_assert_logger_no_file_info(stdout, expr, fn, file, line, msg);
}

inline void console_prog_err_logger_no_file_info(
		std::string_view fn, std::string_view file, int line,
		std::string_view msg)
{
	io_prog_err_logger_no_file_info(stdout, fn, file, line, msg);
}

inline void noop_assert_logger(std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	(void)expr;
	(void)fn;
	(void)file;
	(void)line;
	(void)msg;
}

inline void noop_prog_err_logger(std::string_view fn, std::string_view file,
		int line, std::string_view msg)
{
	(void)fn;
	(void)file;
	(void)line;
	(void)msg;
}

// Logger store
//
// Logger slots are independent (assert/prog-error are updated separately).
// Strong cross-slot consistency is not guaranteed; each individual logger
// load/store is atomic.
class PAssertLoggerStore {
public:
	static void set_assert_logger(AssertLogger logger) noexcept {
		if (!logger) {
			logger = noop_assert_logger;
		}
		assert_logger().store(logger, std::memory_order_release);
	}

	static void set_prog_err_logger(ProgErrLogger logger) noexcept {
		if (!logger) {
			logger = noop_prog_err_logger;
		}
		prog_err_logger().store(logger, std::memory_order_release);
	}

	static AssertLogger get_assert_logger() noexcept {
		return assert_logger().load(std::memory_order_acquire);
	}

	static ProgErrLogger get_prog_err_logger() noexcept {
		return prog_err_logger().load(std::memory_order_acquire);
	}

private:
	static std::atomic<AssertLogger>& assert_logger() noexcept {
		static std::atomic<AssertLogger> slot{stderr_assert_logger};
		return slot;
	}

	static std::atomic<ProgErrLogger>& prog_err_logger() noexcept {
		static std::atomic<ProgErrLogger> slot{stderr_prog_err_logger};
		return slot;
	}
};

/// Called by MUL_RASSERT / MUL_DASSERT (no extra message).
inline void assert_log(std::string_view expr, std::string_view fn,
		std::string_view file, int line)
{
	AssertLogger logger = PAssertLoggerStore::get_assert_logger();
	logger(expr, fn, file, line, {});
}

/// Dispatches a pre-formatted message to the active assert logger.
/// Called by assert_log_fmt after format rendering.
inline void assert_log_msg(std::string_view expr, std::string_view fn,
		std::string_view file, int line, std::string_view msg)
{
	AssertLogger logger = PAssertLoggerStore::get_assert_logger();
	logger(expr, fn, file, line, msg);
}

/// Called by MUL_RASSERT_MSG / MUL_DASSERT_MSG — formats then delegates.
template<typename... Args>
inline void assert_log_fmt(
		std::string_view expr, std::string_view fn,
		std::string_view file, int line,
		std::format_string<Args...> fmt, Args&&... args)
{
	assert_log_msg(expr, fn, file, line,
			std::format(fmt, std::forward<Args>(args)...));
}

/// Called by MUL_PROG_ERR — formats then delegates.
template<typename... Args>
inline void prog_err_log_fmt(
		std::string_view fn, std::string_view file, int line,
		std::format_string<Args...> fmt, Args&&... args)
{
	ProgErrLogger logger = PAssertLoggerStore::get_prog_err_logger();
	logger(fn, file, line, std::format(fmt, std::forward<Args>(args)...));
}

}  // namespace impl

// ============================================================================
// Logger setter implementations
// ============================================================================

inline void passert_set_logger(AssertLogger onAssert,
		ProgErrLogger onProgErr)
{
	impl::PAssertLoggerStore::set_assert_logger(onAssert);
	impl::PAssertLoggerStore::set_prog_err_logger(onProgErr);
}

inline void passert_set_assert_logger(AssertLogger onAssert)
{
	impl::PAssertLoggerStore::set_assert_logger(onAssert);
}

inline void passert_set_prog_err_logger(ProgErrLogger onProgErr)
{
	impl::PAssertLoggerStore::set_prog_err_logger(onProgErr);
}

inline void passert_use_stderr_logger()
{
	passert_set_logger(
		impl::stderr_assert_logger,
		impl::stderr_prog_err_logger);
}

inline void passert_use_console_logger()
{
	passert_set_logger(
		impl::console_assert_logger,
		impl::console_prog_err_logger);
}

inline void passert_use_stderr_logger_no_file_info()
{
	passert_set_logger(
		impl::stderr_assert_logger_no_file_info,
		impl::stderr_prog_err_logger_no_file_info);
}

inline void passert_use_console_logger_no_file_info()
{
	passert_set_logger(
		impl::console_assert_logger_no_file_info,
		impl::console_prog_err_logger_no_file_info);
}

inline void passert_use_noop_logger()
{
	passert_set_logger(nullptr, nullptr);
}

}  // namespace mul

#endif // MUL_BASE_PASSERT_HPP_

// ============================================================================
// Macro definitions.
//
// Deliberately outside the header guard: re-including this header resets
// all behavioral macros so behavior can change within a single TU.
//
// Action customization:
//   MUL_ON_ASSERT_FAIL and MUL_ON_PROG_ERR are user-controlled flags.
//   The header never defines them — it only derives internal _MUL_ASSERT_FAIL
//   and _MUL_PROG_ERR_FAIL from them.  Define/undefine before re-including
//   to change the action for a section:
//
//     #define MUL_ON_ASSERT_FAIL() throw AssertException{}
//     #include "mul/base/passert.hpp"   // re-include picks up the override
//     // ... code in this section ...
//     #undef MUL_ON_ASSERT_FAIL
//     #include "mul/base/passert.hpp"   // re-include restores default (abort)
// ============================================================================

#undef MUL_CASSERT
#undef MUL_CASSERT_MSG
#undef MUL_DASSERT
#undef MUL_DASSERT_MSG
#undef MUL_RASSERT
#undef MUL_RASSERT_MSG
#undef MUL_PROG_ERR
// MUL_ON_ASSERT_FAIL and MUL_ON_PROG_ERR are intentionally NOT undef'd here;
// they are user-controlled flags read (but never defined) by this header.
#undef _MUL_ASSERT_FAIL
#undef _MUL_PROG_ERR_FAIL

/// Compile-time assertion.  Expands to static_assert(_expr).
/// Fails at compile time if _expr is false; produces no runtime code.
/// For compatibility with passert.h, use static_assert if one prefers.
/// @code
///   MUL_CASSERT(sizeof(int) >= 4);
/// @endcode
#define MUL_CASSERT(_expr)            static_assert(_expr)

/// Compile-time assertion with a descriptive message.
/// Expands to static_assert(_expr, _msg); _msg appears in the compiler
/// diagnostic when the assertion fails.  Produces no runtime code.
/// For compatibility with passert.h, use static_assert if one prefers.
/// @code
///   MUL_CASSERT_MSG(sizeof(void*) >= 8, "64-bit platform required");
/// @endcode
#define MUL_CASSERT_MSG(_expr, _msg)  static_assert(_expr, _msg)

// ---------------------------------------------------------------------------
// Action flags: MUL_ON_ASSERT_FAIL and MUL_ON_PROG_ERR.
//
// These are user-controlled flags.  This header never defines them — it
// only derives _MUL_ASSERT_FAIL / _MUL_PROG_ERR_FAIL from them so the
// derived macros are fresh on every re-include without redefinition warnings.
// ---------------------------------------------------------------------------

/// Action executed after an assertion failure is logged.
/// This header never defines this macro; it is a user-controlled flag.
/// When not defined the default action is std::abort().
/// Define before re-including to override for a section of code:
/// @code
///   #define MUL_ON_ASSERT_FAIL() throw AssertException{}
///   #include "mul/base/passert.hpp"   // picks up the override
///   // ... section where assert failure throws instead of aborting ...
///   #undef MUL_ON_ASSERT_FAIL
///   #include "mul/base/passert.hpp"   // restores default (std::abort())
/// @endcode
// (no #define — flag is user-owned; derived below into _MUL_ASSERT_FAIL)

/// Action executed after a program error is logged.
/// This header never defines this macro; it is a user-controlled flag.
/// When not defined the default action is std::abort() in DEBUG builds and
/// a no-op in non-DEBUG builds.  Same define/undef/re-include pattern as
/// MUL_ON_ASSERT_FAIL.
// (no #define — flag is user-owned; derived below into _MUL_PROG_ERR_FAIL)

// Derive internal action macros from the flags above.
#ifdef MUL_ON_ASSERT_FAIL
#  define _MUL_ASSERT_FAIL()  MUL_ON_ASSERT_FAIL()
#else
#  define _MUL_ASSERT_FAIL()  ::std::abort()
#endif

#ifdef MUL_ON_PROG_ERR
#  define _MUL_PROG_ERR_FAIL()  MUL_ON_PROG_ERR()
#elif defined(DEBUG)
#  define _MUL_PROG_ERR_FAIL()  ::std::abort()
#else
#  define _MUL_PROG_ERR_FAIL()  ((void)0)
#endif

/// Debug assertion — active only in DEBUG builds (no-op otherwise).
/// If _expr is false, logs the failure and executes MUL_ON_ASSERT_FAIL()
/// (default: std::abort()).  Disable for all code in a TU by defining
/// MUL_DISABLE_DASSERT before including this header.
/// @code
///   MUL_DASSERT(ptr != nullptr);
/// @endcode
#if defined(MUL_DISABLE_DASSERT) || !defined(DEBUG)
#  define MUL_DASSERT(_expr)           ((void)0)
#else
#  define MUL_DASSERT(_expr)  \
	do {  \
		if (!(_expr)) [[unlikely]] {  \
			::mul::impl::assert_log(  \
				#_expr, __func__, __FILE__, __LINE__);  \
			_MUL_ASSERT_FAIL();  \
		}  \
	} while (false)
#endif

/// Debug assertion with a formatted message — active only in DEBUG builds.
/// Same as MUL_DASSERT but logs an additional message on failure.
/// The message uses std::format syntax and is evaluated only when the
/// assertion fails.
/// @code
///   MUL_DASSERT_MSG(idx < size, "index {} out of range [0, {})", idx, size);
/// @endcode
#if defined(MUL_DISABLE_DASSERT) || !defined(DEBUG)
#  define MUL_DASSERT_MSG(_expr, ...)  ((void)0)
#else
#  define MUL_DASSERT_MSG(_expr, ...)  \
	do {  \
		if (!(_expr)) [[unlikely]] {  \
			::mul::impl::assert_log_fmt(  \
				#_expr, __func__, __FILE__, __LINE__, __VA_ARGS__);  \
			_MUL_ASSERT_FAIL();  \
		}  \
	} while (false)
#endif

/// Runtime assertion — active in all builds (debug and optimized).
/// If _expr is false, logs the failure and executes MUL_ON_ASSERT_FAIL()
/// (default: std::abort()).  Disable for all code in a TU by defining
/// MUL_DISABLE_RASSERT before including this header.
/// @code
///   MUL_RASSERT(fd >= 0);
/// @endcode
#ifdef MUL_DISABLE_RASSERT
#  define MUL_RASSERT(_expr)           ((void)0)
#else
#  define MUL_RASSERT(_expr)  \
	do {  \
		if (!(_expr)) [[unlikely]] {  \
			::mul::impl::assert_log(  \
				#_expr, __func__, __FILE__, __LINE__);  \
			_MUL_ASSERT_FAIL();  \
		}  \
	} while (false)
#endif

/// Runtime assertion with a formatted message — active in all builds.
/// Same as MUL_RASSERT but logs an additional message on failure.
/// The message uses std::format syntax and is evaluated only when the
/// assertion fails.
/// @code
///   MUL_RASSERT_MSG(n > 0, "expected positive count, got {}", n);
/// @endcode
#ifdef MUL_DISABLE_RASSERT
#  define MUL_RASSERT_MSG(_expr, ...)  ((void)0)
#else
#  define MUL_RASSERT_MSG(_expr, ...)  \
	do {  \
		if (!(_expr)) [[unlikely]] {  \
			::mul::impl::assert_log_fmt(  \
				#_expr, __func__, __FILE__, __LINE__, __VA_ARGS__);  \
			_MUL_ASSERT_FAIL();  \
		}  \
	} while (false)
#endif

/// Program error — signals a condition that should never occur in correct
/// code (unreachable branch, violated invariant, etc.).  Active in all
/// builds unless MUL_DISABLE_PROG_ERR is defined.  Logs the message, then
/// executes MUL_ON_PROG_ERR() (default: std::abort() in DEBUG, no-op
/// otherwise).  The message uses std::format syntax.
/// @code
///   MUL_PROG_ERR("unexpected state: value={}, expected={}", v, expected);
/// @endcode
#ifdef MUL_DISABLE_PROG_ERR
#  define MUL_PROG_ERR(...)  ((void)0)
#else
#  define MUL_PROG_ERR(...)  \
	do {  \
		::mul::impl::prog_err_log_fmt(  \
			__func__, __FILE__, __LINE__, __VA_ARGS__);  \
		_MUL_PROG_ERR_FAIL();  \
	} while (false)
#endif
