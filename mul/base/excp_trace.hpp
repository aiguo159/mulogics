/**
@file excp_trace.hpp

@ingroup mulBase

Exception tracing facility that captures the original exception (including
non-std::exception types) and tracks the call stack via source locations.

Usage:
  - THROW_EXCP_TRACE(exception) - Throw with tracing
  - CATCH_RETHROW_EXCP_TRACE - Add current location to trace and rethrow
  - At final handler, use ExcpTrace methods to inspect origin and trace

*/

#ifndef MUL_BASE_EXCP_TRACE_HPP_
#define MUL_BASE_EXCP_TRACE_HPP_

#include <exception>
#include <source_location>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>

#include "mul/base/sloc_trace.hpp"

namespace mul {

/// Exception tracing - captures original exception and source location trace.
///
/// Handles both std::exception-derived types and arbitrary exception types
/// (int, const char*, std::string, etc.) by capturing them in an
/// std::exception_ptr and caching a description.
class ExcpTrace : public std::exception, public SlocTrace {
	std::exception_ptr origin_;
	std::string whatCache_;
	const std::type_info* originType_ = nullptr;

	/// Cache the what() message from the original exception.
	/// Must be called during construction while origin_ is valid.
	/// For std::exception types, uses dynamic typeid for accurate type info.
	/// For non-std::exception types, preserves originType_ if set by template
	/// constructor, otherwise marks as unknown.
	void cacheOriginInfo() noexcept {
		if (!origin_) {
			whatCache_ = "(null exception_ptr)";
			return;
		}

		try {
			std::rethrow_exception(origin_);
		} catch (const std::exception& e) {
			whatCache_ = e.what();
			originType_ = &typeid(e);  // dynamic type is most accurate
		} catch (...) {
			// For non-std::exception types, use originType_ if set by template
			// constructor, otherwise mark as unknown.
			if (originType_) {
				whatCache_ = std::string("(") + originType_->name() + ")";
			} else {
				whatCache_ = "(non-std::exception type)";
			}
		}
	}

public:
	/// Construct from exception_ptr (typically from std::current_exception()).
	/// @param ep The exception pointer to wrap
	/// @param loc Source location where the exception was caught/thrown
	ExcpTrace(std::exception_ptr ep, const std::source_location* loc)
		: origin_{ep}
	{
		cacheOriginInfo();
		if (loc) add_loc(loc);
	}

	/// Construct by capturing an exception directly.
	/// @param e The exception to capture
	/// @param loc Source location where the exception was thrown
	/// @note If passing a base-class reference (e.g., std::exception&), the
	///       static type is captured, not the dynamic type. This causes slicing
	///       in make_exception_ptr. For polymorphic exceptions, prefer catching
	///       and using the exception_ptr constructor with std::current_exception().
	template<typename E>
		requires (!std::is_same_v<std::decay_t<E>, std::exception_ptr> &&
		          !std::is_base_of_v<ExcpTrace, std::decay_t<E>>)
	ExcpTrace(E&& e, const std::source_location* loc)
		: originType_{&typeid(std::decay_t<E>)}  // Capture type at compile time
	{
		// If E has a what() member, capture it before forwarding to exception_ptr
		if constexpr (requires { { e.what() } -> std::convertible_to<const char*>; }) {
			whatCache_ = e.what();
			origin_ = std::make_exception_ptr(std::forward<E>(e));
		} else {
			origin_ = std::make_exception_ptr(std::forward<E>(e));
			cacheOriginInfo();
		}
		if (loc) add_loc(loc);
	}

	// Default copy/move (std::exception_ptr is copyable)
	ExcpTrace(const ExcpTrace&) = default;
	ExcpTrace(ExcpTrace&&) = default;
	ExcpTrace& operator=(const ExcpTrace&) = default;
	ExcpTrace& operator=(ExcpTrace&&) = default;

	/// Returns cached description of the original exception.
	const char* what() const noexcept override {
		return whatCache_.c_str();
	}

	/// Get the original exception pointer.
	std::exception_ptr origin() const noexcept {
		return origin_;
	}

	/// Get type_info of original exception (nullptr if unknown).
	const std::type_info* originType() const noexcept {
		return originType_;
	}

	/// Check if original exception is of type E.
	template<typename E>
	bool originIs() const noexcept {
		if (!originType_) return false;
		return *originType_ == typeid(E);
	}

	/// Try to get the original exception as type E.
	/// @return Pointer to exception if type matches, nullptr otherwise.
	/// @warning The returned pointer is valid only while this ExcpTrace object
	///          exists. Do not store it beyond the lifetime of this object.
	/// @note This is not a cheap operation - it invokes exception dispatch
	///       machinery. Cache the result if you need to access it multiple times.
	template<typename E>
	const E* originAs() const noexcept {
		if (!origin_) return nullptr;
		try {
			std::rethrow_exception(origin_);
		} catch (const E& e) {
			// Safe: exception object lifetime is tied to origin_ (exception_ptr)
			return &e;
		} catch (...) {
			return nullptr;
		}
	}

	/// Rethrow the original exception.
	/// @throws std::logic_error if origin is null (e.g., from MAKE_EXCP_TRACE
	///         called outside a catch block).
	[[noreturn]] void rethrowOrigin() const {
		if (!origin_) {
			throw std::logic_error{"ExcpTrace::rethrowOrigin: null origin"};
		}
		std::rethrow_exception(origin_);
	}

	/// Format full trace with exception info for logging/display.
	std::string formatTrace() const {
		std::ostringstream oss;
		oss << "Exception: " << whatCache_;
		if (originType_) {
			oss << " [" << originType_->name() << "]";
		}
		oss << "\nStack trace:";
		for (const auto* loc : static_cast<const SlocTrace&>(*this)) {
			oss << "\n  at " << loc->function_name()
			    << " (" << loc->file_name() << ":" << loc->line() << ")";
		}
		return oss.str();
	}
};

/// Throw an ExcpTrace with the given exception as the underlying exception
/// and the current source location added to trace.
/// Works with any exception type (std::exception or otherwise).
/// Note: For non-standard types, prefer THROW_EXCP_TRACE_TYPED for better
/// type capture when the expression contains commas (e.g., initializer lists).
#define THROW_EXCP_TRACE(_excp)  \
do { \
	static constexpr auto s_excpLoc = std::source_location::current(); \
	throw ::mul::ExcpTrace{(_excp), &s_excpLoc}; \
} while(0)

/// Catch and rethrow an ExcpTrace exception with the current source location
/// added to trace; if the caught exception is not an ExcpTrace, wraps it in
/// a new ExcpTrace with the current source location.
#define CATCH_RETHROW_EXCP_TRACE \
catch (::mul::ExcpTrace& et) { \
	static constexpr auto s_excpLoc = std::source_location::current(); \
	et.add_loc(&s_excpLoc); \
	throw; \
} catch (...) { \
	static constexpr auto s_excpLoc = std::source_location::current(); \
	throw ::mul::ExcpTrace{std::current_exception(), &s_excpLoc}; \
}

/// Create an ExcpTrace from the current exception.
/// @note Must be called from within an active catch block. If called outside
///       a catch block, std::current_exception() returns null, resulting in
///       an ExcpTrace with what() returning "(null exception_ptr)".
#define MAKE_EXCP_TRACE() \
	([]() -> ::mul::ExcpTrace { \
		static constexpr auto s_excpLoc = std::source_location::current(); \
		return ::mul::ExcpTrace{std::current_exception(), &s_excpLoc}; \
	}())

}  // namespace mul

#endif  // MUL_BASE_EXCP_TRACE_HPP_
