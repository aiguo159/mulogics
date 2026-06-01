/**
@file err_stdec.hpp

std::error_code support for mul::Error.

Provides StdEcDetails to wrap std::error_code as ErrDetails,
allowing unified error handling through mul::Error.

@ingroup mulBase

*/

#ifndef MUL_BASE_ERR_STDEC_HPP_
#define MUL_BASE_ERR_STDEC_HPP_

#include <memory>
#include <system_error>
#include <utility>

#include "mul/base/annotations.h"
#include "mul/base/error.hpp"
#include "mul/base/defs.hpp"

namespace mul {

/// Category name for std::error_code errors.
inline constexpr StrLiteral kStdEcCat{"std_ec"};

/// Base implementation that wraps std::error_code.
class StdEcDetailsBase : public ErrDetails {
protected:
	std::error_code ec_;

public:
	StdEcDetailsBase() noexcept = default;

	explicit StdEcDetailsBase(std::error_code ec) noexcept
		: ec_{ec}
	{}

	StdEcDetailsBase(int ev, const std::error_category& cat) noexcept
		: ec_{ev, cat}
	{}

	/// Return the wrapped std::error_code category name, e.g. generic/system.
	PTR_PERM const char* e_cat() const noexcept override {
		return ec_.category().name();
	}

	PTR_PERM const ErrCategoryId* category_id() const noexcept override {
		return &ErrCategory<kStdEcCat>::instance();
	}

	/// Output the error message from the underlying std::error_code.
	std::ostream& stream_to(std::ostream &os, int) const override {
		try {
			os << ec_.message();
		} catch (...) {
			os << "std error (message unavailable)";
		}
		return os;
	}

	/// Return the error message as a std::string.
	std::string message(int) const override {
		try {
			return ec_.message();
		} catch (...) {
			return "std error (message unavailable)";
		}
	}

	/// Get the underlying std::error_code.
	const std::error_code& native() const noexcept {
		return ec_;
	}

	/// Get mutable access to the underlying std::error_code.
	std::error_code& native() noexcept {
		return ec_;
	}

	/// Get the std error category.
	const std::error_category& std_category() const noexcept {
		return ec_.category();
	}

	/// Get the std category name.
	const char* std_category_name() const noexcept {
		return ec_.category().name();
	}
};

/// Allocator-aware std::error_code details.
/// @tparam heapAlloc If true, del_self() destroys and deallocates with Allocator.
///   If false, del_self() is a no-op and clone() creates a heap instance.
template<bool heapAlloc=false,
		template<typename> typename Allocator=std::allocator>
class StdEcDetailsT : public StdEcDetailsBase,
		private Allocator<StdEcDetailsT<true, Allocator>>
{
public:
	using HeapDetails_t = StdEcDetailsT<true, Allocator>;
	using Alloc_t = Allocator<HeapDetails_t>;
	using AllocTraits_t = std::allocator_traits<Alloc_t>;
	static_assert(Allocator_c<Alloc_t>,
			"Allocator must satisfy Allocator_c for StdEcDetailsT heap type");

	StdEcDetailsT() noexcept = default;

	explicit StdEcDetailsT(std::error_code ec) noexcept
		: StdEcDetailsBase{ec}, Alloc_t{}
	{}

	StdEcDetailsT(int ev, const std::error_category& cat) noexcept
		: StdEcDetailsBase{ev, cat}, Alloc_t{}
	{}

	template<typename... AllocArgs>
	StdEcDetailsT(std::allocator_arg_t, std::error_code ec,
			AllocArgs&&... allocArgs) requires(!heapAlloc)
		: StdEcDetailsBase{ec}, Alloc_t{std::forward<AllocArgs>(allocArgs)...}
	{}

	template<typename... AllocArgs>
	StdEcDetailsT(std::allocator_arg_t, int ev,
			const std::error_category& cat,
			AllocArgs&&... allocArgs) requires(!heapAlloc)
		: StdEcDetailsBase{ev, cat},
		  Alloc_t{std::forward<AllocArgs>(allocArgs)...}
	{}

	void del_self() noexcept override {
		if constexpr (heapAlloc) {
			Alloc_t alloc{static_cast<Alloc_t&>(*this)};
			AllocTraits_t::destroy(alloc, static_cast<HeapDetails_t*>(this));
			AllocTraits_t::deallocate(alloc, static_cast<HeapDetails_t*>(this), 1);
		}
	}

	[[nodiscard]] PTR_OWNER_XFR HeapDetails_t* clone() override {
		return mk_heap_from(*this);
	}

	static HeapDetails_t* mk(std::error_code ec) requires(heapAlloc) {
		return mk_heap_with_alloc(Alloc_t{}, ec);
	}

	static HeapDetails_t* mk(int ev, const std::error_category& cat)
			requires(heapAlloc)
	{
		return mk_heap_with_alloc(Alloc_t{}, ev, cat);
	}

	template<typename... AllocArgs>
	static HeapDetails_t* mk(std::allocator_arg_t, std::error_code ec,
			AllocArgs&&... allocArgs) requires(heapAlloc)
	{
		return mk_heap_with_alloc(Alloc_t{std::forward<AllocArgs>(allocArgs)...},
				ec);
	}

	template<typename... AllocArgs>
	static HeapDetails_t* mk(std::allocator_arg_t, int ev,
			const std::error_category& cat,
			AllocArgs&&... allocArgs) requires(heapAlloc)
	{
		return mk_heap_with_alloc(Alloc_t{std::forward<AllocArgs>(allocArgs)...},
				ev, cat);
	}

private:
	template<bool SrcHeapAlloc>
	static HeapDetails_t* mk_heap_from(
			const StdEcDetailsT<SrcHeapAlloc, Allocator>& src)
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

	StdEcDetailsT(std::allocator_arg_t, const Alloc_t& alloc,
			std::error_code ec) requires(heapAlloc)
		: StdEcDetailsBase{ec}, Alloc_t{alloc}
	{}

	StdEcDetailsT(std::allocator_arg_t, const Alloc_t& alloc,
			int ev, const std::error_category& cat) requires(heapAlloc)
		: StdEcDetailsBase{ev, cat}, Alloc_t{alloc}
	{}

	template<bool, template<typename> typename>
	friend class StdEcDetailsT;
};

template<template<typename> typename Allocator=std::allocator>
using DynaStdEcDetails = StdEcDetailsT<true, Allocator>;

using StdEcDetails = StdEcDetailsT<false>;
using ColoStdEcDetails = StdEcDetailsT<false>;

template<bool heapAlloc, template<typename> typename Allocator>
struct is_colocatable_err_details<StdEcDetailsT<heapAlloc, Allocator>>
		: std::bool_constant<!heapAlloc>
{};

/// Type alias for ColoError with std error details.
using ColoStdEcError = ColoError<ColoStdEcDetails>;


// ============================================================================
// Factory functions
// ============================================================================

/// Create an Error from a std::error_code.
/// @param ec  The std error code.
/// @return An Error wrapping the std error code.
[[nodiscard]] inline Error mk_stdec_error(std::error_code ec) noexcept {
	if (!ec) {
		return Error{};  // No error
	}
	// If details allocation fails, preserve the numeric code and return a
	// degraded Error with null details; type/category extraction will fail.
	DynaStdEcDetails<>* details{};
	try {
		details = DynaStdEcDetails<>::mk(ec);
	} catch (...) {}
	return Error{ec.value(), details};
}

/// Create an Error from a std::error_code using a custom allocator.
template<template<typename> typename Allocator, typename... AllocArgs>
[[nodiscard]] Error mk_stdec_error(std::allocator_arg_t, std::error_code ec,
		AllocArgs&&... allocArgs) noexcept
{
	if (!ec) {
		return Error{};
	}
	// If details allocation fails, preserve the numeric code and return a
	// degraded Error with null details; type/category extraction will fail.
	DynaStdEcDetails<Allocator>* details{};
	try {
		details = DynaStdEcDetails<Allocator>::mk(std::allocator_arg, ec,
				std::forward<AllocArgs>(allocArgs)...);
	} catch (...) {}
	return Error{ec.value(), details};
}

/// Create an Error from std error value and category.
/// @param ev   The error value.
/// @param cat  The std error category.
[[nodiscard]] inline Error mk_stdec_error(
		int ev, const std::error_category& cat) noexcept {
	if (ev == 0) {
		return Error{};
	}
	// If details allocation fails, preserve the numeric code and return a
	// degraded Error with null details; type/category extraction will fail.
	DynaStdEcDetails<>* details{};
	try {
		details = DynaStdEcDetails<>::mk(ev, cat);
	} catch (...) {}
	return Error{ev, details};
}

/// Create an Error from std error value and category using a custom allocator.
template<template<typename> typename Allocator, typename... AllocArgs>
[[nodiscard]] Error mk_stdec_error(std::allocator_arg_t, int ev,
		const std::error_category& cat, AllocArgs&&... allocArgs) noexcept
{
	if (ev == 0) {
		return Error{};
	}
	// If details allocation fails, preserve the numeric code and return a
	// degraded Error with null details; type/category extraction will fail.
	DynaStdEcDetails<Allocator>* details{};
	try {
		details = DynaStdEcDetails<Allocator>::mk(std::allocator_arg, ev, cat,
				std::forward<AllocArgs>(allocArgs)...);
	} catch (...) {}
	return Error{ev, details};
}

/// Create a ColoStdEcError from a std::error_code.
/// @param ec  The std error code.
[[nodiscard]] inline ColoStdEcError mk_colo_stdec_error(
		std::error_code ec) noexcept {
	return ColoStdEcError{ec.value(), ec};
}


// ============================================================================
// Category comparison helpers
// ============================================================================

/// Check if an Error wraps a std error code.
[[nodiscard]] inline bool is_stdec_error(const Error& err) noexcept {
	if (!err.details()) return false;
	const ErrCategoryId* catId = err.details()->category_id();
	return catId == &ErrCategory<kStdEcCat>::instance();
}

/// Get the native std::error_code from an Error, if applicable.
/// @param err  The Error to extract from.
/// @return Pointer to the native error_code, or nullptr if not a std error.
[[nodiscard]] inline const std::error_code* get_stdec_error_code(
		const Error& err) noexcept {
	if (!is_stdec_error(err)) { return nullptr; }
	// Safe: is_stdec_error() validated category_id(), so we know the type.
	auto* details = static_cast<const StdEcDetailsBase*>(err.details());
	return &details->native();
}

/// Check if an Error matches a specific std error condition.
/// @param err  The Error to check.
/// @param ec   The std error code to compare against.
[[nodiscard]] inline bool is_stdec_error(
		const Error& err, std::error_code ec) noexcept {
	if (err.code() != ec.value()) { return false; }
	const auto* native = get_stdec_error_code(err);
	return native && native->category() == ec.category();
}

/// Check if an Error matches a std errc enum value.
/// std has one standard errc enum, so this intentionally takes std::errc
/// rather than being a generic enum template like is_boost_errc().
/// @param err  The Error to check.
/// @param e    The std::errc value.
[[nodiscard]] inline bool is_stdec_errc(
		const Error& err, std::errc e) noexcept {
	if (err.code() != static_cast<int>(e)) { return false; }
	return is_stdec_error(err);
}

}  // namespace mul

#endif  // MUL_BASE_ERR_STDEC_HPP_
