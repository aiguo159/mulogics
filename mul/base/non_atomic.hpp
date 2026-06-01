/**
@file non_atomic.hpp

@brief Non-atomic wrapper with std::atomic-like interface for template
   flexibility.

Provides NonAtomic<T>, a wrapper that mimics std::atomic<T> interface but
performs no synchronization. This enables templatizing classes on counter type:
- Use std::atomic<T> when external synchronization is needed.
- Use NonAtomic<T> when internal synchronization (e.g., mutex) already exists.

@code
	template<template<typename> class Counter = std::atomic>
	class RefCounted {
		Counter<int> refCount_{0};
	public:
		void addRef() { ++refCount_; }
		int releaseRef() { return --refCount_; }
	};

	// Thread-safe version (external atomic ops)
	RefCounted<std::atomic> threadSafe;

	// Non-atomic version (caller ensures synchronization)
	RefCounted<NonAtomic> mutexProtected;
@endcode

@ingroup mulBase
*/

#ifndef MUL_BASE_NON_ATOMIC_HPP_
#define MUL_BASE_NON_ATOMIC_HPP_

#include <atomic>
#include <cstddef>
#include <concepts>
#include <type_traits>

namespace mul {

// ============================================================================
// NonAtomic: std::atomic-like interface without synchronization
// ============================================================================

/// Non-atomic wrapper mimicking std::atomic interface.
///
/// Provides most of std::atomic API for integral and pointer types but
/// without any memory barriers or atomic operations. Use when
/// synchronization is provided externally (e.g., mutex, single-threaded
/// context).
///
/// @tparam T  Integral or pointer type to wrap.
///
/// @note Memory order parameters are accepted but ignored.
/// @note wait()/notify_*() are provided for template compatibility only and
///   are no-ops.
/// @note `volatile NonAtomic<T>` supports the
///   store/load/exchange/compare_exchange_*/fetch_*/wait/notify_* subset
///   only. Compound operators (`=`, `++`, `--`, `+=`, `-=`, `&=`, `|=`,
///   `^=`) are intentionally not provided on `volatile`, mirroring the
///   deprecation direction of `std::atomic` (deprecated in C++20, removed
///   in C++26).
/// @note `NonAtomic<bool>` defines `difference_type` as `bool`. This is a
///   documented divergence from `std::atomic<bool>`, which has no
///   `difference_type`; arithmetic and bitwise APIs remain unavailable for
///   bool via `requires` constraints.
/// @warning Not thread-safe! Caller must ensure proper synchronization.
template<typename T>
	requires (std::integral<T> || std::is_pointer_v<T>)
class NonAtomic {
public:
	using value_type = T;
	using difference_type = std::conditional_t<
			std::is_pointer_v<T>, std::ptrdiff_t, T>;

	// ========================================================================
	// Constructors
	// ========================================================================

	/// Default constructor (value-initialized to 0).
	constexpr NonAtomic() noexcept = default;

	/// Construct with initial value.
	constexpr NonAtomic(T value) noexcept : value_(value) {}

	/// Non-copyable (same as std::atomic).
	NonAtomic(const NonAtomic&) = delete;
	NonAtomic& operator=(const NonAtomic&) = delete;

	// ========================================================================
	// Core operations (std::atomic interface)
	// ========================================================================

	/// Store a value.
	void store(T value,
			std::memory_order /*order*/ = std::memory_order_seq_cst) noexcept
	{
		value_ = value;
	}

	/// Store a value (volatile overload).
	void store(T value,
			std::memory_order /*order*/ = std::memory_order_seq_cst)
			volatile noexcept
	{
		value_ = value;
	}

	/// Load the value.
	T load(
			std::memory_order /*order*/ = std::memory_order_seq_cst)
			const noexcept
	{
		return value_;
	}

	/// Load the value (const volatile overload).
	T load(std::memory_order /*order*/ = std::memory_order_seq_cst)
			const volatile noexcept
	{
		return value_;
	}

	/// Exchange value, return old value.
	T exchange(T value,
			std::memory_order /*order*/ = std::memory_order_seq_cst) noexcept
	{
		T old = value_;
		value_ = value;
		return old;
	}

	/// Exchange value, return old value (volatile overload).
	T exchange(T value,
			std::memory_order /*order*/ = std::memory_order_seq_cst)
			volatile noexcept
	{
		T old = value_;
		value_ = value;
		return old;
	}

	/// Compare and exchange (strong).
	bool compare_exchange_strong(T& expected, T desired,
			std::memory_order /*success*/ = std::memory_order_seq_cst,
			std::memory_order /*failure*/ = std::memory_order_seq_cst)
			noexcept
	{
		if (value_ == expected) {
			value_ = desired;
			return true;
		}
		expected = value_;
		return false;
	}

	/// Compare and exchange (strong, volatile overload).
	bool compare_exchange_strong(T& expected, T desired,
			std::memory_order /*success*/ = std::memory_order_seq_cst,
			std::memory_order /*failure*/ = std::memory_order_seq_cst)
			volatile noexcept
	{
		if (value_ == expected) {
			value_ = desired;
			return true;
		}
		expected = value_;
		return false;
	}

	/// Compare and exchange (weak).
	/// Same as strong for non-atomic.
	bool compare_exchange_weak(T& expected, T desired,
			std::memory_order success = std::memory_order_seq_cst,
			std::memory_order failure = std::memory_order_seq_cst) noexcept {
		return compare_exchange_strong(expected, desired, success, failure);
	}

	/// Compare and exchange (weak, volatile overload).
	bool compare_exchange_weak(T& expected, T desired,
			std::memory_order success = std::memory_order_seq_cst,
			std::memory_order failure = std::memory_order_seq_cst)
			volatile noexcept
	{
		return compare_exchange_strong(expected, desired, success, failure);
	}

	/// Wait for value change (no-op; API compatibility only).
	void wait(T /*old*/,
			std::memory_order /*order*/ = std::memory_order_seq_cst)
			const noexcept
	{}

	/// Wait for value change (no-op; API compatibility only).
	void wait(T /*old*/,
			std::memory_order /*order*/ = std::memory_order_seq_cst)
			const volatile noexcept
	{}

	/// Notify one waiter (no-op; API compatibility only).
	void notify_one() noexcept
	{}

	/// Notify one waiter (no-op; API compatibility only).
	void notify_one() volatile noexcept
	{}

	/// Notify all waiters (no-op; API compatibility only).
	void notify_all() noexcept
	{}

	/// Notify all waiters (no-op; API compatibility only).
	void notify_all() volatile noexcept
	{}

	// ========================================================================
	// Arithmetic operations (std::atomic interface)
	// ========================================================================

	/// Add and return old value.
	T fetch_add(difference_type arg,
			std::memory_order /*order*/ = std::memory_order_seq_cst) noexcept
		requires (!std::same_as<T, bool>)
	{
		T old = value_;
		value_ += arg;
		return old;
	}

	/// Add and return old value (volatile overload).
	T fetch_add(difference_type arg,
			std::memory_order /*order*/ = std::memory_order_seq_cst)
			volatile noexcept
		requires (!std::same_as<T, bool>)
	{
		T old = value_;
		value_ += arg;
		return old;
	}

	/// Subtract and return old value.
	T fetch_sub(difference_type arg,
			std::memory_order /*order*/ = std::memory_order_seq_cst) noexcept
		requires (!std::same_as<T, bool>)
	{
		T old = value_;
		value_ -= arg;
		return old;
	}

	/// Subtract and return old value (volatile overload).
	T fetch_sub(difference_type arg,
			std::memory_order /*order*/ = std::memory_order_seq_cst)
			volatile noexcept
		requires (!std::same_as<T, bool>)
	{
		T old = value_;
		value_ -= arg;
		return old;
	}

	/// Bitwise AND and return old value.
	T fetch_and(T arg, std::memory_order /*order*/ = std::memory_order_seq_cst)
			noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		T old = value_;
		value_ &= arg;
		return old;
	}

	/// Bitwise AND and return old value (volatile overload).
	T fetch_and(T arg, std::memory_order /*order*/ = std::memory_order_seq_cst)
			volatile noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		T old = value_;
		value_ &= arg;
		return old;
	}

	/// Bitwise OR and return old value.
	T fetch_or(T arg, std::memory_order /*order*/ = std::memory_order_seq_cst)
			noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		T old = value_;
		value_ |= arg;
		return old;
	}

	/// Bitwise OR and return old value (volatile overload).
	T fetch_or(T arg, std::memory_order /*order*/ = std::memory_order_seq_cst)
			volatile noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		T old = value_;
		value_ |= arg;
		return old;
	}

	/// Bitwise XOR and return old value.
	T fetch_xor(T arg, std::memory_order /*order*/ = std::memory_order_seq_cst)
			noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		T old = value_;
		value_ ^= arg;
		return old;
	}

	/// Bitwise XOR and return old value (volatile overload).
	T fetch_xor(T arg, std::memory_order /*order*/ = std::memory_order_seq_cst)
			volatile noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		T old = value_;
		value_ ^= arg;
		return old;
	}

	// ========================================================================
	// Operators (std::atomic interface)
	// ========================================================================

	/// Implicit conversion to T.
	operator T() const noexcept { return value_; }

	/// Implicit conversion to T (const volatile overload).
	operator T() const volatile noexcept { return value_; }

	/// Assignment from T.
	T operator=(T value) noexcept {
		value_ = value;
		return value;
	}

	/// Pre-increment.
	T operator++() noexcept requires (!std::same_as<T, bool>) {
		return ++value_;
	}

	/// Post-increment.
	T operator++(int) noexcept requires (!std::same_as<T, bool>) {
		return value_++;
	}

	/// Pre-decrement.
	T operator--() noexcept requires (!std::same_as<T, bool>) {
		return --value_;
	}

	/// Post-decrement.
	T operator--(int) noexcept requires (!std::same_as<T, bool>) {
		return value_--;
	}

	/// Add-assign.
	T operator+=(difference_type arg) noexcept
		requires (!std::same_as<T, bool>)
	{
		return value_ += arg;
	}

	/// Subtract-assign.
	T operator-=(difference_type arg) noexcept
		requires (!std::same_as<T, bool>)
	{
		return value_ -= arg;
	}

	/// AND-assign.
	T operator&=(T arg) noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		return value_ &= arg;
	}

	/// OR-assign.
	T operator|=(T arg) noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		return value_ |= arg;
	}

	/// XOR-assign.
	T operator^=(T arg) noexcept
		requires (std::integral<T> && !std::same_as<T, bool>)
	{
		return value_ ^= arg;
	}

	// ========================================================================
	// Misc (std::atomic interface)
	// ========================================================================

	/// Always lock-free (no locks needed for non-atomic).
	static constexpr bool is_always_lock_free = true;

	/// Check if lock-free.
	bool is_lock_free() const noexcept { return true; }

	/// Check if lock-free (const volatile overload).
	bool is_lock_free() const volatile noexcept { return true; }

private:
	T value_{};
};

// Verify interface compatibility with std::atomic
static_assert(std::is_same_v<NonAtomic<int>::value_type, int>);
static_assert(NonAtomic<int>::is_always_lock_free);
static_assert(
		std::is_same_v<NonAtomic<int*>::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<NonAtomic<int>::difference_type, int>);

}  // namespace mul

#endif  // MUL_BASE_NON_ATOMIC_HPP_
