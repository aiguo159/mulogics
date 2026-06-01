/**
@file err_boost.hpp

Boost error_code support for mul::Error.

Provides BoostErrorDetails to wrap boost::system::error_code as ErrDetails,
allowing unified error handling through mul::Error.

@ingroup mulBase

*/

#ifndef MUL_BASE_ERR_BOOST_HPP_
#define MUL_BASE_ERR_BOOST_HPP_

#include <memory>
#include <utility>

#include <boost/system/error_code.hpp>

#include "mul/base/annotations.h"
#include "mul/base/error.hpp"
#include "mul/base/defs.hpp"

namespace mul {

/// Category name for boost::system::error_code errors.
inline constexpr StrLiteral kBoostErrCat{"boost"};

/// Base implementation that wraps boost::system::error_code.
class BoostErrorDetailsBase : public ErrDetails {
protected:
	boost::system::error_code ec_;

public:
	BoostErrorDetailsBase() noexcept = default;

	explicit BoostErrorDetailsBase(boost::system::error_code ec) noexcept
		: ec_{ec}
	{}

	BoostErrorDetailsBase(int ev,
			const boost::system::error_category& cat) noexcept
		: ec_{ev, cat}
	{}

	/// Return the wrapped boost::system::error_code category name.
	PTR_PERM const char* e_cat() const noexcept override {
		return ec_.category().name();
	}

	PTR_PERM const ErrCategoryId* category_id() const noexcept override {
		return &ErrCategory<kBoostErrCat>::instance();
	}

	/// Output the error message from the underlying boost::system::error_code.
	std::ostream& stream_to(std::ostream &os, int) const override {
		try {
			os << ec_.message();
		} catch (...) {
			os << "boost error (message unavailable)";
		}
		return os;
	}

	/// Return the error message as a std::string.
	std::string message(int) const override {
		try {
			return ec_.message();
		} catch (...) {
			return "boost error (message unavailable)";
		}
	}

	/// Get the underlying boost::system::error_code.
	const boost::system::error_code& native() const noexcept {
		return ec_;
	}

	/// Get mutable access to the underlying boost::system::error_code.
	boost::system::error_code& native() noexcept {
		return ec_;
	}

	/// Get the boost error category.
	const boost::system::error_category& boost_category() const noexcept {
		return ec_.category();
	}

	/// Get the boost category name.
	const char* boost_category_name() const noexcept {
		return ec_.category().name();
	}
};

/// Allocator-aware boost::system::error_code details.
/// @tparam heapAlloc If true, del_self() destroys and deallocates with
///   Allocator; if false, del_self() is a no-op and clone() creates a heap
///   instance.
template<bool heapAlloc=false,
		template<typename> typename Allocator=std::allocator>
class BoostErrorDetailsT : public BoostErrorDetailsBase,
		private Allocator<BoostErrorDetailsT<true, Allocator>>
{
public:
	using HeapDetails_t = BoostErrorDetailsT<true, Allocator>;
	using Alloc_t = Allocator<HeapDetails_t>;
	using AllocTraits_t = std::allocator_traits<Alloc_t>;
	static_assert(Allocator_c<Alloc_t>,
			"Allocator must satisfy Allocator_c for BoostErrorDetailsT heap type"
	);

	BoostErrorDetailsT() noexcept = default;

	explicit BoostErrorDetailsT(boost::system::error_code ec) noexcept
		: BoostErrorDetailsBase{ec}, Alloc_t{}
	{}

	BoostErrorDetailsT(int ev,
			const boost::system::error_category& cat) noexcept
		: BoostErrorDetailsBase{ev, cat}, Alloc_t{}
	{}

	template<typename... AllocArgs>
	BoostErrorDetailsT(std::allocator_arg_t,
			boost::system::error_code ec,
			AllocArgs&&... allocArgs) requires(!heapAlloc)
		: BoostErrorDetailsBase{ec},
		  Alloc_t{std::forward<AllocArgs>(allocArgs)...}
	{}

	template<typename... AllocArgs>
	BoostErrorDetailsT(std::allocator_arg_t, int ev,
			const boost::system::error_category& cat,
			AllocArgs&&... allocArgs) requires(!heapAlloc)
		: BoostErrorDetailsBase{ev, cat},
		  Alloc_t{std::forward<AllocArgs>(allocArgs)...}
	{}

	void del_self() noexcept override {
		if constexpr (heapAlloc) {
			Alloc_t alloc{static_cast<Alloc_t&>(*this)};
			AllocTraits_t::destroy(alloc, static_cast<HeapDetails_t*>(this));
			AllocTraits_t::deallocate(
					alloc, static_cast<HeapDetails_t*>(this), 1);
		}
	}

	[[nodiscard]] PTR_OWNER_XFR HeapDetails_t* clone() override {
		return mk_heap_from(*this);
	}

	static HeapDetails_t* mk(boost::system::error_code ec) requires(heapAlloc) {
		return mk_heap_with_alloc(Alloc_t{}, ec);
	}

	static HeapDetails_t* mk(int ev,
			const boost::system::error_category& cat) requires(heapAlloc)
	{
		return mk_heap_with_alloc(Alloc_t{}, ev, cat);
	}

	template<typename... AllocArgs>
	static HeapDetails_t* mk(std::allocator_arg_t,
			boost::system::error_code ec,
			AllocArgs&&... allocArgs) requires(heapAlloc)
	{
		return mk_heap_with_alloc(
				Alloc_t{std::forward<AllocArgs>(allocArgs)...}, ec);
	}

	template<typename... AllocArgs>
	static HeapDetails_t* mk(std::allocator_arg_t, int ev,
			const boost::system::error_category& cat,
			AllocArgs&&... allocArgs) requires(heapAlloc)
	{
		return mk_heap_with_alloc(
				Alloc_t{std::forward<AllocArgs>(allocArgs)...}, ev, cat);
	}

private:
	template<bool SrcHeapAlloc>
	static HeapDetails_t* mk_heap_from(
			const BoostErrorDetailsT<SrcHeapAlloc, Allocator>& src)
	{
		return mk_heap_with_alloc(Alloc_t{static_cast<const Alloc_t&>(src)},
				src.ec_);
	}

	template<typename... Args>
	static HeapDetails_t* mk_heap_with_alloc(Alloc_t alloc, Args&&... args)
	{
		auto* p = AllocTraits_t::allocate(alloc, 1);
		try {
			new(p) HeapDetails_t(std::allocator_arg, alloc,
					std::forward<Args>(args)...);
		} catch (...) {
			AllocTraits_t::deallocate(alloc, p, 1);
			throw;
		}
		return p;
	}

	inline void* operator new(size_t, void* ptr) { return ptr; }

	BoostErrorDetailsT(std::allocator_arg_t, const Alloc_t& alloc,
			boost::system::error_code ec) requires(heapAlloc)
		: BoostErrorDetailsBase{ec}, Alloc_t{alloc}
	{}

	BoostErrorDetailsT(std::allocator_arg_t, const Alloc_t& alloc, int ev,
			const boost::system::error_category& cat) requires(heapAlloc)
		: BoostErrorDetailsBase{ev, cat}, Alloc_t{alloc}
	{}

	template<bool, template<typename> typename>
	friend class BoostErrorDetailsT;
};

template<template<typename> typename Allocator=std::allocator>
using DynaBoostErrorDetails = BoostErrorDetailsT<true, Allocator>;

using BoostErrorDetails = BoostErrorDetailsT<false>;
using ColoBoostErrorDetails = BoostErrorDetailsT<false>;

template<bool heapAlloc, template<typename> typename Allocator>
struct is_colocatable_err_details<BoostErrorDetailsT<heapAlloc, Allocator>>
		: std::bool_constant<!heapAlloc>
{};

/// Type alias for ColoError with boost error details.
using ColoBoostError = ColoError<ColoBoostErrorDetails>;


// ============================================================================
// Factory functions
// ============================================================================

/// Create an Error from a boost::system::error_code.
/// @param ec  The boost error code.
/// @return An Error wrapping the boost error code.
[[nodiscard]] inline Error mk_boost_error(boost::system::error_code ec) noexcept
{
	if (!ec) {
		return Error{};  // No error
	}
	// If details allocation fails, preserve the numeric code and return a
	// degraded Error with null details; type/category extraction will fail.
	DynaBoostErrorDetails<>* details{};
	try {
		details = DynaBoostErrorDetails<>::mk(ec);
	} catch (...) {}
	return Error{ec.value(), details};
}

/// Create an Error from a boost::system::error_code using a custom allocator.
template<template<typename> typename Allocator, typename... AllocArgs>
[[nodiscard]] Error mk_boost_error(std::allocator_arg_t,
		boost::system::error_code ec, AllocArgs&&... allocArgs) noexcept
{
	if (!ec) {
		return Error{};
	}
	// If details allocation fails, preserve the numeric code and return a
	// degraded Error with null details; type/category extraction will fail.
	DynaBoostErrorDetails<Allocator>* details{};
	try {
		details = DynaBoostErrorDetails<Allocator>::mk(std::allocator_arg, ec,
				std::forward<AllocArgs>(allocArgs)...);
	} catch (...) {}
	return Error{ec.value(), details};
}

/// Create an Error from boost error value and category.
/// @param ev   The error value.
/// @param cat  The boost error category.
[[nodiscard]] inline Error mk_boost_error(
		int ev, const boost::system::error_category& cat) noexcept {
	if (ev == 0) {
		return Error{};
	}
	// If details allocation fails, preserve the numeric code and return a
	// degraded Error with null details; type/category extraction will fail.
	DynaBoostErrorDetails<>* details{};
	try {
		details = DynaBoostErrorDetails<>::mk(ev, cat);
	} catch (...) {}
	return Error{ev, details};
}

/// Create an Error from boost error value and category using a custom allocator.
template<template<typename> typename Allocator, typename... AllocArgs>
[[nodiscard]] Error mk_boost_error(std::allocator_arg_t, int ev,
		const boost::system::error_category& cat,
		AllocArgs&&... allocArgs) noexcept
{
	if (ev == 0) {
		return Error{};
	}
	// If details allocation fails, preserve the numeric code and return a
	// degraded Error with null details; type/category extraction will fail.
	DynaBoostErrorDetails<Allocator>* details{};
	try {
		details = DynaBoostErrorDetails<Allocator>::mk(std::allocator_arg, ev,
				cat, std::forward<AllocArgs>(allocArgs)...);
	} catch (...) {}
	return Error{ev, details};
}

/// Create a ColoBoostError from a boost::system::error_code.
/// @param ec  The boost error code.
[[nodiscard]] inline ColoBoostError mk_colo_boost_error(
		boost::system::error_code ec) noexcept {
	return ColoBoostError{ec.value(), ec};
}

// ============================================================================
// Category comparison helpers
// ============================================================================

/// Check if an Error wraps a boost error code.
[[nodiscard]] inline bool is_boost_error(const Error& err) noexcept {
	if (!err.details()) return false;
	const ErrCategoryId* catId = err.details()->category_id();
	return catId == &ErrCategory<kBoostErrCat>::instance();
}

/// Get the native boost::system::error_code from an Error, if applicable.
/// @param err  The Error to extract from.
/// @return Pointer to the native error_code, or nullptr if not a boost error.
[[nodiscard]] inline const boost::system::error_code* get_boost_error_code(
		const Error& err) noexcept {
	if (!is_boost_error(err)) return nullptr;
	// Safe: is_boost_error() validated category_id(), so we know the type.
	auto* details = static_cast<const BoostErrorDetailsBase*>(err.details());
	return &details->native();
}

/// Check if an Error matches a specific boost error condition.
/// @param err  The Error to check.
/// @param ec   The boost error code to compare against.
[[nodiscard]] inline bool is_boost_error(
		const Error& err, boost::system::error_code ec) noexcept {
	if (err.code() != ec.value()) return false;
	const auto* native = get_boost_error_code(err);
	return native && native->category() == ec.category();
}

/// Check if an Error matches a boost errc enum value.
/// @param err  The Error to check.
/// @param e    The boost::system::errc value.
template<typename ErrcEnum>
	requires std::is_enum_v<ErrcEnum>
[[nodiscard]] inline bool is_boost_errc(const Error& err, ErrcEnum e) noexcept {
	if (err.code() != static_cast<int>(e)) return false;
	return is_boost_error(err);
}

}  // namespace mul

#endif  // MUL_BASE_ERR_BOOST_HPP_
