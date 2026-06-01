/**
@file non_atomic_unit.cpp

@brief Unit tests for NonAtomic.
*/

#include "mul/base/non_atomic.hpp"
#include "mul/base/unit.h"

#include <atomic>
#include <type_traits>

namespace mul {
namespace {

template<typename T>
concept HasFetchAdd_c = requires(NonAtomic<T> x) {
	x.fetch_add(1);
};

template<typename T>
concept HasBitAndAssign_c = requires(NonAtomic<T> x) {
	x &= static_cast<T>(1);
};

// ============================================================================
// Basic operations
// ============================================================================

TEST_FN(non_atomic, construct_default, eMulUtContinueOnFail, {
	NonAtomic<int> a;
	TEST_EQ(a.load(), 0);
})

TEST_FN(non_atomic, construct_value, eMulUtContinueOnFail, {
	NonAtomic<int> a{42};
	TEST_EQ(a.load(), 42);
})

TEST_FN(non_atomic, store_load, eMulUtContinueOnFail, {
	NonAtomic<int> a{0};
	a.store(123);
	TEST_EQ(a.load(), 123);

	// Memory order ignored but accepted
	a.store(456, std::memory_order_relaxed);
	TEST_EQ(a.load(std::memory_order_acquire), 456);
})

TEST_FN(non_atomic, exchange, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int old = a.exchange(20);
	TEST_EQ(old, 10);
	TEST_EQ(a.load(), 20);
})

TEST_FN(non_atomic, compare_exchange_success, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int expected = 10;
	bool success = a.compare_exchange_strong(expected, 20);
	TEST_TRUE(success);
	TEST_EQ(a.load(), 20);
	TEST_EQ(expected, 10);  // unchanged on success
})

TEST_FN(non_atomic, compare_exchange_failure, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int expected = 5;  // wrong expectation
	bool success = a.compare_exchange_strong(expected, 20);
	TEST_FALSE(success);
	TEST_EQ(a.load(), 10);  // unchanged
	TEST_EQ(expected, 10);  // updated to actual value
})

TEST_FN(non_atomic, compare_exchange_weak, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int expected = 10;
	// For NonAtomic, weak == strong
	bool success = a.compare_exchange_weak(expected, 20);
	TEST_TRUE(success);
	TEST_EQ(a.load(), 20);

	int expected2 = 5;  // wrong expectation
	bool fail = a.compare_exchange_weak(expected2, 99);
	TEST_FALSE(fail);
	TEST_EQ(a.load(), 20);   // unchanged
	TEST_EQ(expected2, 20);  // updated to actual value
})

// ============================================================================
// Fetch operations
// ============================================================================

TEST_FN(non_atomic, fetch_add, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int old = a.fetch_add(5);
	TEST_EQ(old, 10);
	TEST_EQ(a.load(), 15);
})

TEST_FN(non_atomic, fetch_sub, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int old = a.fetch_sub(3);
	TEST_EQ(old, 10);
	TEST_EQ(a.load(), 7);
})

TEST_FN(non_atomic, fetch_and, eMulUtContinueOnFail, {
	NonAtomic<unsigned> a{0b1111};
	unsigned old = a.fetch_and(0b1010);
	TEST_EQ(old, 0b1111u);
	TEST_EQ(a.load(), 0b1010u);
})

TEST_FN(non_atomic, fetch_or, eMulUtContinueOnFail, {
	NonAtomic<unsigned> a{0b1010};
	unsigned old = a.fetch_or(0b0101);
	TEST_EQ(old, 0b1010u);
	TEST_EQ(a.load(), 0b1111u);
})

TEST_FN(non_atomic, fetch_xor, eMulUtContinueOnFail, {
	NonAtomic<unsigned> a{0b1111};
	unsigned old = a.fetch_xor(0b1010);
	TEST_EQ(old, 0b1111u);
	TEST_EQ(a.load(), 0b0101u);
})

// ============================================================================
// Operators
// ============================================================================

TEST_FN(non_atomic, implicit_conversion, eMulUtContinueOnFail, {
	NonAtomic<int> a{42};
	int val = a;  // implicit conversion
	TEST_EQ(val, 42);
})

TEST_FN(non_atomic, assignment_operator, eMulUtContinueOnFail, {
	NonAtomic<int> a{0};
	int ret = (a = 99);
	TEST_EQ(ret, 99);
	TEST_EQ(a.load(), 99);
})

TEST_FN(non_atomic, pre_increment, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int ret = ++a;
	TEST_EQ(ret, 11);
	TEST_EQ(a.load(), 11);
})

TEST_FN(non_atomic, post_increment, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int ret = a++;
	TEST_EQ(ret, 10);
	TEST_EQ(a.load(), 11);
})

TEST_FN(non_atomic, pre_decrement, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int ret = --a;
	TEST_EQ(ret, 9);
	TEST_EQ(a.load(), 9);
})

TEST_FN(non_atomic, post_decrement, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int ret = a--;
	TEST_EQ(ret, 10);
	TEST_EQ(a.load(), 9);
})

TEST_FN(non_atomic, compound_add, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int ret = (a += 5);
	TEST_EQ(ret, 15);
	TEST_EQ(a.load(), 15);
})

TEST_FN(non_atomic, compound_sub, eMulUtContinueOnFail, {
	NonAtomic<int> a{10};
	int ret = (a -= 3);
	TEST_EQ(ret, 7);
	TEST_EQ(a.load(), 7);
})

TEST_FN(non_atomic, compound_and, eMulUtContinueOnFail, {
	NonAtomic<unsigned> a{0b1111};
	unsigned ret = (a &= 0b1010);
	TEST_EQ(ret, 0b1010u);
	TEST_EQ(a.load(), 0b1010u);
})

TEST_FN(non_atomic, compound_or, eMulUtContinueOnFail, {
	NonAtomic<unsigned> a{0b1010};
	unsigned ret = (a |= 0b0101);
	TEST_EQ(ret, 0b1111u);
	TEST_EQ(a.load(), 0b1111u);
})

TEST_FN(non_atomic, compound_xor, eMulUtContinueOnFail, {
	NonAtomic<unsigned> a{0b1111};
	unsigned ret = (a ^= 0b1010);
	TEST_EQ(ret, 0b0101u);
	TEST_EQ(a.load(), 0b0101u);
})

// ============================================================================
// Type traits and misc
// ============================================================================

TEST_FN(non_atomic, is_always_lock_free, eMulUtContinueOnFail, {
	TEST_TRUE(NonAtomic<int>::is_always_lock_free);
	NonAtomic<int> a;
	TEST_TRUE(a.is_lock_free());
})

TEST_FN(non_atomic, value_type, eMulUtContinueOnFail, {
	TEST_TRUE((std::is_same_v<NonAtomic<int>::value_type, int>));
	TEST_TRUE((std::is_same_v<NonAtomic<long>::value_type, long>));
})

TEST_FN(non_atomic, non_copyable, eMulUtContinueOnFail, {
	TEST_FALSE(std::is_copy_constructible_v<NonAtomic<int>>);
	TEST_FALSE(std::is_copy_assignable_v<NonAtomic<int>>);
	TEST_FALSE(std::is_move_constructible_v<NonAtomic<int>>);
	TEST_FALSE(std::is_move_assignable_v<NonAtomic<int>>);
})

TEST_FN(non_atomic, bool_ops, eMulUtContinueOnFail, {
	static_assert(!HasFetchAdd_c<bool>);
	static_assert(!HasBitAndAssign_c<bool>);

	NonAtomic<bool> b{false};
	TEST_FALSE(b.load());
	b.store(true);
	TEST_TRUE(b.load());

	bool expected = true;
	bool swapped = b.compare_exchange_strong(expected, false);
	TEST_TRUE(swapped);
	TEST_FALSE(b.load());

	bool old = b.exchange(true);
	TEST_FALSE(old);
	TEST_TRUE(b.load());

	// compare_exchange_weak failure path: actual=true, expected=false.
	bool exp = false;
	bool ok = b.compare_exchange_weak(exp, false);
	TEST_FALSE(ok);
	TEST_TRUE(exp);  // expected updated to actual value
	TEST_TRUE(b.load());
})

TEST_FN(non_atomic, pointer_ops, eMulUtContinueOnFail, {
	int arr[] = {10, 20, 30, 40};
	NonAtomic<int*> p{arr};

	int* old = p.fetch_add(2);
	TEST_EQ(old, arr);
	TEST_EQ(p.load(), arr + 2);

	old = p.fetch_sub(1);
	TEST_EQ(old, arr + 2);
	TEST_EQ(p.load(), arr + 1);

	int* val = ++p;
	TEST_EQ(val, arr + 2);
	TEST_EQ(p.load(), arr + 2);

	val = p--;
	TEST_EQ(val, arr + 2);
	TEST_EQ(p.load(), arr + 1);

	val = (p += 2);
	TEST_EQ(val, arr + 3);
	TEST_EQ(p.load(), arr + 3);

	val = (p -= 3);
	TEST_EQ(val, arr);
	TEST_EQ(p.load(), arr);
})

TEST_FN(non_atomic, wait_notify_compat, eMulUtContinueOnFail, {
	NonAtomic<int> a{7};
	a.wait(7);
	a.notify_one();
	a.notify_all();

	const NonAtomic<int> ca{8};
	ca.wait(8);

	volatile NonAtomic<int> va{9};
	va.wait(9);
	va.notify_one();
	va.notify_all();

	TEST_EQ(a.load(), 7);
	TEST_EQ(ca.load(), 8);
	TEST_EQ(va.load(), 9);
})

// Volatile compound operators are intentionally not provided (mirrors
// std::atomic's C++20 deprecation / C++26 removal).
template<typename T>
concept HasPreInc_c = requires(T& t) { ++t; };
template<typename T>
concept HasPreDec_c = requires(T& t) { --t; };
template<typename T>
concept HasAddAssign_c = requires(T& t) { t += 1; };
template<typename T>
concept HasSubAssign_c = requires(T& t) { t -= 1; };
template<typename T>
concept HasAndAssign_c = requires(T& t) { t &= 1u; };
template<typename T>
concept HasOrAssign_c = requires(T& t) { t |= 1u; };
template<typename T>
concept HasXorAssign_c = requires(T& t) { t ^= 1u; };
template<typename T>
concept HasAssign_c = requires(T& t) { t = 1; };
static_assert(!HasPreInc_c<volatile NonAtomic<int>>);
static_assert(!HasPreDec_c<volatile NonAtomic<int>>);
static_assert(!HasAddAssign_c<volatile NonAtomic<int>>);
static_assert(!HasSubAssign_c<volatile NonAtomic<int>>);
static_assert(!HasAndAssign_c<volatile NonAtomic<unsigned>>);
static_assert(!HasOrAssign_c<volatile NonAtomic<unsigned>>);
static_assert(!HasXorAssign_c<volatile NonAtomic<unsigned>>);
static_assert(!HasAssign_c<volatile NonAtomic<int>>);
// Sanity: non-volatile does support them.
static_assert(HasPreInc_c<NonAtomic<int>>);
static_assert(HasPreDec_c<NonAtomic<int>>);
static_assert(HasAddAssign_c<NonAtomic<int>>);
static_assert(HasSubAssign_c<NonAtomic<int>>);
static_assert(HasAndAssign_c<NonAtomic<unsigned>>);
static_assert(HasOrAssign_c<NonAtomic<unsigned>>);
static_assert(HasXorAssign_c<NonAtomic<unsigned>>);
static_assert(HasAssign_c<NonAtomic<int>>);

static_assert(std::is_same_v<NonAtomic<int>::difference_type, int>);
static_assert(std::is_same_v<NonAtomic<int*>::difference_type,
		std::ptrdiff_t>);
static_assert(std::is_same_v<NonAtomic<bool>::difference_type, bool>);

TEST_FN(non_atomic, various_int_types, eMulUtContinueOnFail, {
	NonAtomic<char> a{1};
	NonAtomic<short> b{2};
	NonAtomic<int> c{3};
	NonAtomic<long> d{4};
	NonAtomic<long long> e{5};
	NonAtomic<unsigned> f{6};
	NonAtomic<size_t> g{7};

	TEST_EQ(a.load(), 1);
	TEST_EQ(b.load(), 2);
	TEST_EQ(c.load(), 3);
	TEST_EQ(d.load(), 4);
	TEST_EQ(e.load(), 5);
	TEST_EQ(f.load(), 6u);
	TEST_EQ(g.load(), 7u);
})

// ============================================================================
// Template usage pattern (the main use case)
// ============================================================================

template<template<typename> class Counter>
class RefCounter {
public:
	explicit RefCounter(int initial = 0) : count_(initial) {}
	void add() { ++count_; }
	int release() { return --count_; }
	int get() const { return count_.load(); }
private:
	Counter<int> count_;
};

TEST_FN(non_atomic, template_with_std_atomic, eMulUtContinueOnFail, {
	RefCounter<std::atomic> counter{0};
	counter.add();
	counter.add();
	TEST_EQ(counter.get(), 2);
	TEST_EQ(counter.release(), 1);
})

TEST_FN(non_atomic, template_with_non_atomic, eMulUtContinueOnFail, {
	RefCounter<NonAtomic> counter{0};
	counter.add();
	counter.add();
	TEST_EQ(counter.get(), 2);
	TEST_EQ(counter.release(), 1);
})

}  // namespace
}  // namespace mul
