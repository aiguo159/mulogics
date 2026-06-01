/**
@file static_allocator.hpp

@brief "Static" allocators that allocate from a given "static" resource, with std::allocator-compatible interface.

The main idea is to have allocator types that use a (global) static memory
resource (for PMR) or a static allocator instance (for StaticStdAllocator),
so that the allocator "bakes in" the resource it uses.
This allows to define an object type with allocator type (thus the underlying
allocator itself) "baked in" and type-erased objects don't need to contain the
allocator (pointer/reference), saving memory.

There are two downsides of this design:
- The underlying resource/allocator must be set before any allocation.
- To use a different static resource/allocator, one must define a new type.
The two allocators defined here use tags to specialize types.

In practice, an application either doesn't use custom allocators at all, or only
uses a small set of allocator types; thus there will no extra burden with this
approach compared to passing allocator instances around (for the latter case).
However, the first downside makes it unsuitable in static initialization code
where the order of initialization can't be guaranteed.

Provides:
- NullMemoryResource: PMR resource that throws std::bad_alloc (fail-fast).
- StaticPmrAllocator: std::allocator-compatible using static PMR resource.
- NullStdAllocator: std::allocator-compatible that throws std::bad_alloc
  (fail-fast).
- StaticStdAllocator: std::allocator-compatible using static allocator instance.

StaticPmrAllocator and StaticStdAllocator follow std::allocator interface so
they can be used anywhere std::allocator is expected (containers, algorithms).

@ingroup mulBase
*/

#ifndef MUL_BASE_STATIC_ALLOCATOR_HPP_
#define MUL_BASE_STATIC_ALLOCATOR_HPP_

#include <cassert>
#include <cstddef>
#include <concepts>
#include <limits>
#include <new>
#include <memory>
#include <memory_resource>
#include <optional>
#include <type_traits>

#include "mul/base/defs.hpp"

namespace mul {

// ============================================================================
// NullMemoryResource: Fail-fast resource for detecting missing configuration
// ============================================================================

/// A memory_resource that throws std::bad_alloc on allocate.
/// Used as default for StaticPmrAllocator to fail fast if resource not set.
class NullMemoryResource final : public std::pmr::memory_resource {
public:
	static NullMemoryResource* instance() noexcept {
		static NullMemoryResource inst;
		return &inst;
	}

	// Non-copyable, non-movable
	NullMemoryResource(const NullMemoryResource&) = delete;
	NullMemoryResource& operator=(const NullMemoryResource&) = delete;

private:
	NullMemoryResource() = default;
	[[noreturn]] void* do_allocate(size_t /*bytes*/, size_t /*alignment*/) override {
		throw std::bad_alloc{};
	}

	void do_deallocate(void* /*p*/, size_t /*bytes*/,
	                   size_t /*alignment*/) noexcept override {
		// No-op
	}

	bool do_is_equal(const memory_resource& other) const noexcept override {
		return this == &other;
	}
};


// ============================================================================
// StaticPmrAllocator: PMR-based allocator with std::allocator interface
// ============================================================================

/// Allocator using a static std::pmr::memory_resource, with std::allocator API.
///
/// The memory resource is stored as a static member per (T, Tag) combination.
/// This allows type-erased usage where different derived types use different
/// allocators, with the allocator "baked into" the type via Tag.
///
/// Follows std::allocator interface so it works with standard containers,
/// algorithms, and allocator_traits.
///
/// @tparam T    The type to allocate.
/// @tparam Tag  Type tag to create distinct allocator types. Each unique
///              (T, Tag) pair has its own resource pointer.
///
/// @note Default resource is NullMemoryResource (throws std::bad_alloc).
///       You MUST call set_resource() before any allocation.
///
/// @code
///     // Define allocator for a specific type and pool
///     using MyObjAlloc = StaticPmrAllocator<MyObj, struct MyPoolTag>;
///     MyObjAlloc::set_resource(&my_pool);  // Required!
///
///     MyObjAlloc alloc;
///     auto* p = alloc.allocate(1);
///     alloc.deallocate(p, 1);
///
///     // Use with containers
///     std::vector<int, StaticPmrAllocator<int, MyPoolTag>> vec;
/// @endcode
template<typename T, typename Tag = void>
class StaticPmrAllocator {
	/// The memory resource. Defaults to NullMemoryResource (fail-fast).
	/// Each (T, Tag) specialization has its own resource pointer.
	static inline PTR_BORROWED std::pmr::memory_resource* resource_ =
			NullMemoryResource::instance();

public:
	// ========================================================================
	// Required types (std::allocator interface)
	// ========================================================================

	using value_type = T;

	// ========================================================================
	// Static resource management
	// ========================================================================

	/// Set the memory resource. Call before any allocation.
	/// @warning Changing after allocations may cause undefined behavior.
	static void set_resource(ARG_BORROW std::pmr::memory_resource* mr)
			noexcept
	{
		resource_ = mr;
	}

	/// Get the current memory resource.
	static PTR_BORROWED std::pmr::memory_resource* get_resource() noexcept {
		return resource_;
	}

	// ========================================================================
	// Constructors (std::allocator interface)
	// ========================================================================

	/// Default constructor.
	constexpr StaticPmrAllocator() noexcept = default;

	/// Copy constructor (allocators are stateless instances).
	constexpr StaticPmrAllocator(const StaticPmrAllocator&) noexcept = default;

	/// Rebind copy constructor.
	template<typename U>
	constexpr StaticPmrAllocator(
		const StaticPmrAllocator<U, Tag>& /*other*/) noexcept {}

	// ========================================================================
	// Allocation (std::allocator interface)
	// ========================================================================

	/// Allocate memory for n objects of type T.
	/// @param n  Number of objects to allocate space for.
	/// @return Pointer to allocated memory.
	/// @note Memory is uninitialized.
	[[nodiscard]] T* allocate(size_t n) {
		if (n > max_size()) {
			throw std::bad_array_new_length();
		}
		void* p = resource_->allocate(n * sizeof(T), alignof(T));
		return static_cast<T*>(p);
	}

	/// Deallocate memory for n objects of type T.
	/// @param p  Pointer to memory to deallocate.
	/// @param n  Number of objects (must match allocate call).
	void deallocate(T* p, size_t n) noexcept {
		resource_->deallocate(p, n * sizeof(T), alignof(T));
	}

	// ========================================================================
	// Optional members (provided for convenience, allocator_traits has defaults)
	// ========================================================================

	/// Maximum number of objects that can be allocated.
	static constexpr size_t max_size() noexcept {
		return std::numeric_limits<size_t>::max() / sizeof(T);
	}

	// ========================================================================
	// Comparison (std::allocator interface)
	// ========================================================================

	/// Allocators are equal if they use the same resource.
	template<typename U>
	bool operator==(const StaticPmrAllocator<U, Tag>& /*other*/) const noexcept {
		return resource_ == StaticPmrAllocator<U, Tag>::get_resource();
	}
};

static_assert(Allocator_c<StaticPmrAllocator<int>>);


// ============================================================================
// NullStdAllocator: Fail-fast allocator for detecting missing configuration
// ============================================================================

/// A std::allocator-compatible allocator that throws std::bad_alloc.
/// Used as default for StaticStdAllocator to fail fast if not configured.
template<typename T>
struct NullStdAllocator {
	using value_type = T;

	constexpr NullStdAllocator() noexcept = default;

	template<typename U>
	constexpr NullStdAllocator(const NullStdAllocator<U>&) noexcept {}

	[[noreturn]] [[nodiscard]] T* allocate(size_t /*n*/) {
		throw std::bad_alloc{};
	}

	void deallocate(T* /*p*/, size_t /*n*/) noexcept {
		// No-op
	}

	template<typename U>
	constexpr bool operator==(const NullStdAllocator<U>&) const noexcept {
		return true;
	}
};

static_assert(Allocator_c<NullStdAllocator<int>>);


// ============================================================================
// StaticStdAllocator: Wrapper using a static std::allocator-compatible instance
// ============================================================================

/// Allocator using a static std::allocator-compatible instance.
///
/// Similar to StaticPmrAllocator but wraps any std::allocator-compatible
/// allocator template instead of a PMR memory_resource. Each Value_t
/// specialization caches a rebound allocator instance that is lazily
/// constructed on first use (via set_allocator or rebind copy constructor).
///
/// @tparam Value_t      The type to allocate.
/// @tparam Allocator_tt The underlying allocator template (e.g.,
///   	    std::allocator).
/// @tparam Tag          Type tag to create distinct allocator families.
///
/// @note Default: unconfigured, throws std::bad_alloc.
///       You MUST call set_allocator() before any allocation.
///
/// @code
///     // Define allocator type
///     template<typename T>
///     using MyAlloc = StaticStdAllocator<T, std::allocator>;
///
///     // Configure with any Allocator_tt<U>, rebound allocators created lazily
///     std::allocator<int> source;
///     MyAlloc<int>::set_allocator(source);
///
///     // Use allocator statically, or via an instance which is stateless and
///     // interchangeable with any other instance.
///     // Both share the same underlying allocator instance.
///     MyAlloc<int> allocator;
///     int *p = allocator.allocate(1);  // or MyAlloc<int>::allocate(1);
///     allocator.deallocate(p, 1);  // or MyAlloc<int>::deallocate(p, 1);
///     // Works with node-based containers! Rebind auto-configures.
///     std::list<int, MyAlloc<int>> myList;
///     myList.push_back(42);
/// @endcode

template<typename Value_t, template<typename> class Allocator_tt, typename Tag>
class StaticStdAllocator;

/// Storage for StaticStdAllocator - shared across all Value_t for same
/// (Allocator_tt, Tag).
/// Stores a single global canonical allocator instance that all Value_t
/// variants can rebind from.
template<template<typename> class Allocator_tt, typename Tag>
struct StaticStdAllocatorStorage {
	template<typename, template<typename> class, typename>
	friend class StaticStdAllocator;

	private:
	/// Set canonical allocator from any Allocator_tt<U>. Called exactly once.
	template<typename U>
	static void set_canonical(Allocator_tt<U>& source) {
		canonical_.emplace(source);
	}

	/// Canonical allocator shared by all Value_t specializations in this family.
	static inline std::optional<Allocator_tt<char>> canonical_;
};

template<typename Value_t,
         template<typename> class Allocator_tt = std::allocator,
         typename Tag = void>
class StaticStdAllocator {
	using Storage = StaticStdAllocatorStorage<Allocator_tt, Tag>;

public:
	using Alloc_t = Allocator_tt<Value_t>;
	static_assert(Allocator_c<Alloc_t>,
			"Allocator_tt<Value_t> must satisfy Allocator_c concept");

	// ========================================================================
	// Required types (std::allocator interface)
	// ========================================================================

	using value_type = Value_t;

	// ========================================================================
	// Rebind support for node-based containers
	// ========================================================================

	template<typename U>
	struct rebind {
		using other = StaticStdAllocator<U, Allocator_tt, Tag>;
	};

	// ========================================================================
	// Static allocator management
	// ========================================================================

	/// Set allocator from any Allocator_tt<U>.
	/// All Value_t variants will share this.
	/// @param source  Reference to allocator instance (copied internally).
	/// @warning Must be called before any allocation, once for each
	///    (Allocator_tt, Tag) family.
	///    Calling more than once is a programming error (asserted in debug).
	template<typename U>
	static void set_allocator(Allocator_tt<U>& source) {
		if (!Storage::canonical_.has_value()) {
			Storage::set_canonical(source);
		} else {
			//@note: for stateless allocators (e.g. std::allocator), all
			// instances are equivalent, so we could allow multiple
			// set_allocator calls with different instances without error.
			// For statefull allocators, it is also possible for different
			// instances to be equivalent (e.g., backed by the same memory
			// pool). Since we have no way to reliably detect this, we choose to
			// assert in debug builds to catch potential misconfigurations,
			// while in non-debug builds we ignore extra calls to avoid crashing
			// or undefined behavior.
			//@todo: logging.
			// //#include <typeinfo>
			// fprintf(stderr, "StaticStdAllocator already set for allocator=%s\n",
			// 		typeid(Allocator_tt<char>).name());
			//@todo: use MUL_PROG_ERR for its extran benefits (logging,
			// non-termination to do unit testing in debug builds).
			assert(false && "StaticStdAllocator: allocator already set");
			// Non-debug behavior: ignore extra set_allocator calls.
		}
		// Always initialize our Value_t allocator (in case called via rebind).
		ensure_configured();
	}

	/// Get the current allocator instance for this Value_t.
	/// @return Pointer to allocator, or nullptr if not configured.
	static Alloc_t* get_allocator() noexcept {
		return allocator_;
	}

	/// Check if allocator has been configured.
	static bool is_configured() noexcept {
		return allocator_ != nullptr;
	}

	// ========================================================================
	// Constructors (std::allocator interface)
	// ========================================================================

	/// Default constructor - ensures allocator is configured if source exists.
	/// Not constexpr because it may construct the allocator instance on first
	/// use.
	StaticStdAllocator() noexcept(
			std::is_nothrow_constructible_v<Alloc_t, Allocator_tt<char>&>)
	{
		ensure_configured();
	}

	/// Copy constructor.
	StaticStdAllocator(const StaticStdAllocator&) noexcept = default;

	/// Rebind copy constructor.
	template<typename U>
	StaticStdAllocator(const StaticStdAllocator<U, Allocator_tt, Tag>&)
			noexcept(std::is_nothrow_constructible_v<Alloc_t,
					Allocator_tt<char>&>)
	{
		ensure_configured();
	}

	// ========================================================================
	// Allocation (std::allocator interface)
	// ========================================================================

	/// Allocate memory for n objects.
	/// @throws std::bad_alloc if not configured.
	[[nodiscard]] value_type* allocate(size_t n) {
		if (!allocator_) {
			throw std::bad_alloc();
		}
		return allocator_->allocate(n);
	}

	/// Deallocate memory for n objects.
	/// @note No-op if allocator not configured (defensive for teardown).
	void deallocate(value_type* p, size_t n) noexcept {
		if (allocator_) {
			allocator_->deallocate(p, n);
		}
	}

	// ========================================================================
	// Comparison (std::allocator interface)
	// ========================================================================

	/// Allocators with same (Allocator_tt, Tag) are equal.
	/// @note All rebound copies derive from the same canonical source, so they
	///       are interoperable for standard allocators like std::allocator.
	///       Exotic stateful allocators with instance-identity semantics may
	///       not be fully supported.
	template<typename U>
	constexpr bool operator==(
			const StaticStdAllocator<U, Allocator_tt, Tag>&) const noexcept
	{
		return true;  // Same family shares underlying allocator state
	}

private:
	/// Lazily construct allocator for this Value_t from shared source.
	/// @note noexcept conditional on Alloc_t copy constructor.
	static void ensure_configured() noexcept(
			std::is_nothrow_constructible_v<Alloc_t, Allocator_tt<char>&>)
	{
		if (!allocator_ && Storage::canonical_.has_value()) {
			// Construct our allocator via rebind copy ctor from source
			static Alloc_t rebound(*Storage::canonical_);
			allocator_ = &rebound;
		}
	}

	/// Cached allocator instance for this Value_t. Lazily initialized.
	static inline Alloc_t* allocator_ = nullptr;
};

static_assert(Allocator_c<StaticStdAllocator<int, std::allocator>>);


// ============================================================================
// Helper: Construct/Destroy using allocator
// ============================================================================

/// Allocate and construct a single object using an allocator.
/// @tparam Alloc  Allocator type satisfying Allocator_c.
template<Allocator_c Alloc, typename... Args>
[[nodiscard]] auto allocator_new(Alloc& alloc, Args&&... args)
	-> typename Alloc::value_type* {
	using T = typename Alloc::value_type;
	T* p = alloc.allocate(1);
	try {
		std::construct_at(p, std::forward<Args>(args)...);
	} catch (...) {
		alloc.deallocate(p, 1);
		throw;
	}
	return p;
}

/// Destroy and deallocate a single object using an allocator.
/// @tparam Alloc  Allocator type satisfying Allocator_c.
template<Allocator_c Alloc>
void allocator_delete(Alloc& alloc, typename Alloc::value_type* p) noexcept {
	if (p) {
		std::destroy_at(p);
		alloc.deallocate(p, 1);
	}
}

}  // namespace mul

#endif  // MUL_BASE_STATIC_ALLOCATOR_HPP_
