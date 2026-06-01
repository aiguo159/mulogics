/**
@file err_trace.hpp

@brief Error tracing support.

Provides two tracing mechanisms:
1. ErrTrace<ErrType> - wraps any error type (like std::error_code) with SlocTrace
2. TracedErrDetails - wraps ErrDetails with source location trace for mul::Error

TracedErrDetails is analogous to ExcpTrace for exceptions: it stores the
original error details and builds a trace of source locations as the error
is passed up through layers.

@ingroup mulBase

*/

#ifndef MUL_BASE_ERR_TRACE_HPP_
#define MUL_BASE_ERR_TRACE_HPP_

#include <chrono>
#include <source_location>
#include <system_error>

#include "mul/base/error.hpp"
#include "mul/base/sloc_trace.hpp"

namespace mul {

/// Error tracing.
template<class ErrType=std::error_code>
class ErrTrace : public ErrType, public SlocTrace {
	std::chrono::system_clock::time_point when_;

public:
	using Err_t = ErrType;

	template <class ... Types>
	ErrTrace(Types&& ... args) noexcept : ErrType{std::forward<Types>(args)...}
	{}

	~ErrTrace() = default;

	template<class ... Types>
	inline void set_err(const std::source_location *loc,
			Types&& ... details) noexcept
	{
		ErrType::assign(std::forward<Types>(details)...);
		SlocTrace::add_loc(loc);
	}
};

using ErrTrace_ = ErrTrace<>;

#define MUL_ERROR_TRACE_SET(_errTracePtr, ...)  \
do { static auto s_errLoc = std::source_location::current();  \
	_errTracePtr->set_err(&s_errLoc, __VA_ARGS__);  \
} while (false)

#define MUL_ERROR_TRACE_ADD(_errTracePtr)  \
do { static auto s_errLoc = std::source_location::current();  \
	_errTracePtr->add_loc(&s_errLoc);  \
} while (false)


// ============================================================================
// TracedErrDetails - ErrDetails wrapper with source location trace
// ============================================================================

namespace detail {

/// Marker interface to check if an ErrDetails is TracedErrDetails
/// without requiring RTTI/dynamic_cast on the actual template type.
struct TracedErrDetailsMarker {
	virtual ~TracedErrDetailsMarker() = default;
};

}  // namespace detail


/// ErrDetails that wraps another error's details and accumulates source
/// locations as the error propagates up the call stack.
///
/// This is analogous to ExcpTrace for exceptions: it stores the original
/// error details and builds a trace of source locations as the error
/// is passed up through layers.
///
/// Ownership model:
/// - TracedErrDetails OWNS the original ErrDetails (will del_self() it)
/// - UNLESS the original is itself a TracedErrDetails, in which case
///   we just add to its trace (no double-wrapping)
///
/// Usage patterns:
///
/// 1. Return-based tracing (heap-allocated):
/// @code
///   Error load_config(...) {
///       Error err = read_file(...);
///       if (err) {
///           return MUL_ADD_ERR_TRACE(err);  // Adds this location
///       }
///       return {};
///   }
/// @endcode
///
/// 2. Inbound argument tracing (colocated):
/// @code
///   // Caller opts-in to tracing by passing ColoError<TracedErrDetails<>>
///   void do_work(ColoError<TracedErrDetails<>>* err) {
///       if (some_failure) {
///           err->assign(code, TracedErrDetails<>{some_details});
///           MUL_COLO_ERR_TRACE_ADD(err);
///       }
///   }
/// @endcode
///
/// @tparam heapAlloc  If true, del_self() deletes; if false, it's a no-op.
/// @tparam Allocator  Allocator template for heap allocation.
/// @tparam Deleter    Deleter type for deallocation.
template<bool heapAlloc = true,
         template<typename> typename Allocator = std::allocator,
         class Deleter = StdDel>
class TracedErrDetails : public ErrDetails,
                         public detail::TracedErrDetailsMarker {
public:
	using Self_t = TracedErrDetails<heapAlloc, Allocator, Deleter>;
	using HeapSelf_t = TracedErrDetails<true, Allocator, Deleter>;

	// Allow other instantiations to access private members for clone().
	template<bool, template<typename> typename, class>
	friend class TracedErrDetails;

private:
	ErrDetails* cause_;   ///< The wrapped error details (owned).
	SlocTrace trace_;     ///< Accumulated source locations.

	/// Placement new for factory.
	void* operator new(size_t, void* ptr) noexcept {
		return ptr;
	}

public:
	/// Default constructor - no cause, empty trace.
	TracedErrDetails() noexcept : cause_{nullptr} {}

	/// Construct with a cause (takes ownership).
	explicit TracedErrDetails(ErrDetails* cause) noexcept
		: cause_{cause}
	{}

	~TracedErrDetails() override {
		if (cause_) {
			cause_->del_self();
		}
	}

	/// Copy constructor - clones the cause.
	TracedErrDetails(const TracedErrDetails& other) noexcept
		: cause_{other.cause_ ? other.cause_->clone() : nullptr},
		  trace_{other.trace_}
	{}

	/// Move constructor.
	TracedErrDetails(TracedErrDetails&& other) noexcept
		: cause_{other.cause_}, trace_{std::move(other.trace_)}
	{
		other.cause_ = nullptr;
	}

	/// Copy assignment - clones the cause.
	TracedErrDetails& operator=(const TracedErrDetails& other) noexcept {
		if (this != &other) {
			if (cause_) {
				cause_->del_self();
			}
			cause_ = other.cause_ ? other.cause_->clone() : nullptr;
			trace_ = other.trace_;
		}
		return *this;
	}

	/// Move assignment.
	TracedErrDetails& operator=(TracedErrDetails&& other) noexcept {
		if (this != &other) {
			if (cause_) {
				cause_->del_self();
			}
			cause_ = other.cause_;
			trace_ = std::move(other.trace_);
			other.cause_ = nullptr;
		}
		return *this;
	}

	/// Factory to create a heap-allocated TracedErrDetails wrapping the given
	/// cause.
	/// @param cause  The ErrDetails to wrap (takes ownership).
	/// @return Heap-allocated TracedErrDetails.
	[[nodiscard]] static HeapSelf_t* mk(ErrDetails* cause) {
		auto* p = Allocator<HeapSelf_t>().allocate(1);
		new(p) HeapSelf_t(cause);
		return p;
	}

	/// Add a source location to the trace.
	void add_loc(const std::source_location* loc) {
		trace_.add_loc(loc);
	}

	/// Set the cause (takes ownership, deletes old cause if any).
	void set_cause(ErrDetails* cause) noexcept {
		if (cause_) {
			cause_->del_self();
		}
		cause_ = cause;
	}

	/// Get the original (wrapped) ErrDetails.
	PTR_LIFETIME_BOUND ErrDetails* cause() const noexcept {
		return cause_;
	}

	/// Get the source location trace.
	const SlocTrace& trace() const noexcept {
		return trace_;
	}

	/// Get mutable trace for adding locations.
	SlocTrace& trace() noexcept {
		return trace_;
	}

	// --- ErrDetails interface ---

	PTR_PERM const char* e_cat() const noexcept override {
		return cause_ ? cause_->e_cat() : kcs::psNone;
	}

	PTR_PERM const ErrCategoryId* category_id() const noexcept override {
		return cause_ ? cause_->category_id() : nullptr;
	}

	/// Output the error message from the wrapped cause.
	std::ostream& stream_to(std::ostream &os, int ec) const override {
		if (cause_) {
			cause_->stream_to(os, ec);
		} else {
			os << kcs::psNone;
		}
		return os;
	}

	/// Return the error message from the wrapped cause.
	std::string message(int ec) const override {
		if (cause_) {
			return cause_->message(ec);
		}
		return kcs::psNone;
	}

	/// Return C-string message from the wrapped cause, if available.
	PTR_LIFETIME_BOUND const char* e_mssg_or_null(int ec) const noexcept override {
		return cause_ ? cause_->e_mssg_or_null(ec) : kcs::psNone;
	}

	void del_self() noexcept override {
		if constexpr (heapAlloc) {
			Deleter()(this);
		}
		// For colocated (heapAlloc=false), destructor handles cause cleanup.
	}

	[[nodiscard]] PTR_OWNER_XFR ErrDetails* clone() noexcept override {
		// Always clone to heap-allocated version.
		ErrDetails* causeCopy = cause_ ? cause_->clone() : nullptr;
		HeapSelf_t* copy = mk(causeCopy);
		// Copy the trace using iterators.
		for (const auto* loc : trace_) {
			copy->trace_.add_loc(loc);
		}
		return copy;
	}
};

/// Type alias for heap-allocated TracedErrDetails (for use with Error).
template<template<typename> typename Allocator = std::allocator,
         class Deleter = StdDel>
using DynaTracedErrDetails = TracedErrDetails<true, Allocator, Deleter>;

/// Type alias for colocated TracedErrDetails (for use with ColoError).
template<template<typename> typename Allocator = std::allocator,
         class Deleter = StdDel>
using ColoTracedErrDetails = TracedErrDetails<false, Allocator, Deleter>;


// ============================================================================
// TracedErrDetails Helper Functions
// ============================================================================

/// Check if an ErrDetails is a TracedErrDetails (any instantiation).
/// Returns the TracedErrDetails pointer if traced, nullptr otherwise.
inline detail::TracedErrDetailsMarker* as_traced_marker(ErrDetails* details)
		noexcept
{
	if (!details) return nullptr;
	return dynamic_cast<detail::TracedErrDetailsMarker*>(details);
}

/// Check if an ErrDetails is a TracedErrDetails (any instantiation).
/// Returns the TracedErrDetails pointer cast to the specified type.
template<bool heapAlloc = true,
         template<typename> typename Allocator = std::allocator,
         class Deleter = StdDel>
inline TracedErrDetails<heapAlloc, Allocator, Deleter>*
		as_traced(ErrDetails* details) noexcept
{
	if (!details) return nullptr;
	auto* marker = dynamic_cast<detail::TracedErrDetailsMarker*>(details);
	if (marker) {
		return static_cast<TracedErrDetails<heapAlloc, Allocator, Deleter>*>(details);
	}
	return nullptr;
}

/// Check if an Error has TracedErrDetails.
template<bool heapAlloc = true,
         template<typename> typename Allocator = std::allocator,
         class Deleter = StdDel>
inline TracedErrDetails<heapAlloc, Allocator, Deleter>*
		as_traced(const Error& err) noexcept
{
	return as_traced<heapAlloc, Allocator, Deleter>(err.details());
}

namespace detail {

/// Implementation for MUL_ADD_ERR_TRACE macro.
/// Takes a pointer to a static source_location for stable address.
template<template<typename> typename Allocator = std::allocator,
         class Deleter = StdDel>
[[nodiscard]] inline Error add_err_trace_impl(Error&& err,
		const std::source_location* loc) noexcept
{
	if (!err.failed()) {
		return Error{};
	}

	int code = err.code();
	ErrDetails* details = err.details();

	// Check if already traced (any instantiation).
	auto* marker = as_traced_marker(details);
	if (marker) {
		// Already traced - clone and add location to the clone.
		// We must clone because err still owns the original.
		// details is the original ErrDetails*, use it directly for clone().
		ErrDetails* clonedDetails = details->clone();
		// The clone is a TracedErrDetails, cast via marker.
		auto* tracedClone = dynamic_cast<TracedErrDetailsMarker*>(clonedDetails);
		if (tracedClone) {
			// Add location to the cloned trace.
			// We know it's a TracedErrDetails, use the heap version for casting.
			static_cast<TracedErrDetails<true, Allocator, Deleter>*>(
				clonedDetails)->add_loc(loc);
		}
		return Error{code, clonedDetails};
	}

	// Not traced - wrap in TracedErrDetails.
	// Clone the details since err still owns them.
	ErrDetails* detailsCopy = details ? details->clone() : nullptr;
	auto* newTraced = TracedErrDetails<true, Allocator, Deleter>::mk(detailsCopy);
	newTraced->add_loc(loc);
	return Error{code, newTraced};
}

}  // namespace detail


/// Macro to add error trace with stable source_location storage.
/// Uses static local to ensure pointer stability (like CATCH_RETHROW_EXCP_TRACE).
///
/// @code
///   Error err = some_operation();
///   if (err) {
///       return MUL_ADD_ERR_TRACE(err);
///   }
/// @endcode
#define MUL_ADD_ERR_TRACE(_err)  \
	([&]() -> ::mul::Error {  \
		static auto s_errLoc = std::source_location::current();  \
		return ::mul::detail::add_err_trace_impl(  \
			std::move(_err), &s_errLoc);  \
	}())

/// Create a new error with tracing from the start.
/// @param _code    Error code.
/// @param _details Error details (takes ownership).
///
/// @code
///   return MUL_MAKE_ERR_TRACED(42, new MyErrDetails{"something failed"});
/// @endcode
#define MUL_MAKE_ERR_TRACED(_code, _details)  \
	([&]() -> ::mul::Error {  \
		static auto s_errLoc = std::source_location::current();  \
		auto* traced = ::mul::TracedErrDetails<true>::mk(_details);  \
		traced->add_loc(&s_errLoc);  \
		return ::mul::Error{(_code), traced};  \
	}())

/// Add trace location to a ColoError<ColoTracedErrDetails<>>.
/// For use with inbound error arguments where caller opts-in to tracing.
///
/// @code
///   void do_work(ColoError<ColoTracedErrDetails<>>* err) {
///       if (some_failure) {
///           auto* cause = DynaStrErrMssg<"mycat">::mk("failed");
///           err->assign(code, ColoTracedErrDetails<>{cause});
///           MUL_COLO_ERR_TRACE_ADD(err);
///       }
///   }
/// @endcode
#define MUL_COLO_ERR_TRACE_ADD(_coloErrPtr)  \
do { static auto s_errLoc = std::source_location::current();  \
	(_coloErrPtr)->details().add_loc(&s_errLoc);  \
} while (false)


}  // namespace mul

#endif  // MUL_BASE_ERR_TRACE_HPP_
