/**
@file occasional.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE_OCCASIONAL_HPP_
#define MUL_BASE_OCCASIONAL_HPP_

#include <atomic>
#include <cstdint>

#include "mul/base/defs.hpp"

namespace mul {

namespace occ_policy {

template <typename T>
struct AtomicWrap {
	std::atomic<T> val_{0};
	
	inline AtomicWrap() noexcept = default;
	inline explicit AtomicWrap(T init) noexcept : val_{init} {}
	
	inline T fetch_add(T inc, 
			std::memory_order order = std::memory_order_relaxed) noexcept {
		return val_.fetch_add(inc, order);
	}
	inline T load(std::memory_order order = std::memory_order_relaxed)
			const noexcept {
		return val_.load(order);
	}
	inline T exchange(T v, std::memory_order order = std::memory_order_seq_cst)
			noexcept {
		return val_.exchange(v, order);
	}
};

template <typename T>
struct SingleThreadWrap {
	T val_{0};
	
	inline SingleThreadWrap() noexcept = default;
	inline explicit SingleThreadWrap(T init) noexcept : val_{init} {}
	
	inline T fetch_add(T inc, std::memory_order = std::memory_order_relaxed) 
			noexcept {
		T old = val_;
		val_ += inc;
		return old;
	}
	inline T load(std::memory_order = std::memory_order_relaxed) const noexcept
	{
		return val_;
	}
	inline T exchange(T v, std::memory_order = std::memory_order_seq_cst)
			noexcept {
		T old = val_;
		val_ = v;
		return old;
	}
};

} // namespace occ_policy


template <template<typename> class CounterPolicy>
class OnceOnlyImpl {
	CounterPolicy<int> done_{0};

public:
	inline bool permit() noexcept {
		if (done_.load(std::memory_order_relaxed) == 0) {
			const int old = done_.exchange(1);
			return old == 0;
		}
		return false;
	}

	inline bool operator()() noexcept {
		return permit();
	}

	OnceOnlyImpl() noexcept = default;

	OnceOnlyImpl(const OnceOnlyImpl&) = delete;
	OnceOnlyImpl& operator=(const OnceOnlyImpl&) = delete;
};

using OnceOnly = OnceOnlyImpl<occ_policy::AtomicWrap>;
using OnceOnlySt = OnceOnlyImpl<occ_policy::SingleThreadWrap>;

// Use std::call_once() instead.
template<class Fn_t, class ... Types>
inline void do_once(OnceOnly &oc, Fn_t &&fn, Types&& ... args)
{
	if (oc.permit()) { fn(std::forward<Types>(args)...); }
}

template<class Fn_t, class ... Types>
inline void do_once_st(OnceOnlySt &oc, Fn_t &&fn, Types&& ... args)
{
	if (oc.permit()) { fn(std::forward<Types>(args)...); }
}

/// Named & indexed do_once() control.
template<StrLiteral, int _idx=0, class Fn_t, class ... Types>
void do_once(Fn_t &&fn, Types&& ... args)
{
	static OnceOnly oc;
	if (oc.permit()) { fn(std::forward<Types>(args)...); }
}

template<StrLiteral, int _idx=0, class Fn_t, class ... Types>
void do_once_st(Fn_t &&fn, Types&& ... args)
{
	static OnceOnlySt oc;
	if (oc.permit()) { fn(std::forward<Types>(args)...); }
}


template<template<typename> class CounterPolicy = occ_policy::AtomicWrap>
class FirstN {
	// At 2G-ops per-sec, it takes > 256 years to wrap-around.
	// Should be enough for nearly all practicalities.
	CounterPolicy<uint64_t> cnt_{0};

	const uint64_t n_;

public:
	explicit FirstN(uint64_t n) noexcept : n_{n}
	{}

	FirstN(const FirstN&) = delete;
	FirstN& operator=(const FirstN&) = delete;

	inline bool permit() noexcept {
		auto old = cnt_.fetch_add(1);
		return old < n_;
	}

	inline bool operator()() noexcept {
		return permit();
	}
};

using FirstNSt = FirstN<occ_policy::SingleThreadWrap>;
using FirstN_ = FirstN<>;

template<int n, template<typename> class CounterPolicy = occ_policy::AtomicWrap>
struct FirstNx : public FirstN<CounterPolicy> {
	FirstNx() noexcept : FirstN<CounterPolicy>{n}
	{}
};

template<template<typename> class CounterPolicy = occ_policy::AtomicWrap>
class AfterN {
	CounterPolicy<uint64_t> cnt_{0};

	const uint64_t n_;

public:
	explicit AfterN(uint64_t n) noexcept : n_{n}
	{}

	AfterN(const AfterN&) = delete;
	AfterN& operator=(const AfterN&) = delete;

	inline bool permit() noexcept {
		auto old = cnt_.fetch_add(1);
		return old >= n_;
	}

	inline bool operator()() noexcept {
		return permit();
	}
};

using AfterNSt = AfterN<occ_policy::SingleThreadWrap>;
using AfterN_ = AfterN<>;

template<int n, template<typename> class CounterPolicy = occ_policy::AtomicWrap>
struct AfterNx : public AfterN<CounterPolicy> {
	AfterNx() noexcept : AfterN<CounterPolicy>{n}
	{}
};

template<template<typename> class CounterPolicy = occ_policy::AtomicWrap>
class OnceEvery2 {
	CounterPolicy<uint64_t> cnt_{1};

public:
	inline bool permit() noexcept {
		auto old = cnt_.fetch_add(1);
		return fn::is_even(old);
	}

	inline bool operator()() noexcept {
		return permit();
	}

	OnceEvery2() noexcept = default;

	OnceEvery2(const OnceEvery2&) = delete;
	OnceEvery2& operator=(const OnceEvery2&) = delete;
};

using OnceEvery2St = OnceEvery2<occ_policy::SingleThreadWrap>;
using OnceEvery2_ = OnceEvery2<>;

template<template<typename> class CounterPolicy = occ_policy::AtomicWrap>
class OnceEveryN {
	CounterPolicy<uint64_t> cnt_{1};

	const uint64_t n_;

public:
	explicit OnceEveryN(uint64_t n) noexcept : n_{n}
	{}

	OnceEveryN(const OnceEveryN&) = delete;
	OnceEveryN& operator=(const OnceEveryN&) = delete;

	inline bool permit() noexcept {
		auto old = cnt_.fetch_add(1);
		return (old % n_) == 0;
	}

	inline bool operator()() noexcept {
		return permit();
	}
};

using OnceEveryNSt = OnceEveryN<occ_policy::SingleThreadWrap>;
using OnceEveryN_ = OnceEveryN<>;

template<int n, template<typename> class CounterPolicy = occ_policy::AtomicWrap>
struct OnceEveryNx : public OnceEveryN<CounterPolicy> {
	OnceEveryNx() noexcept : OnceEveryN<CounterPolicy>{n}
	{}
};

template<class OccasionCtl, class Fn_t, class ... Types>
inline void occasionaly(OccasionCtl &oc, Fn_t &&fn, Types&& ... args)
{
	if (oc.permit()) { fn(std::forward<Types>(args)...); }
}

template<class OccasionCtl, class Fn_t, class ... Types>
inline void occasionaly_here(Fn_t &&fn, Types&& ... args)
{
	static OccasionCtl oc;
	if (oc.permit()) { fn(std::forward<Types>(args)...); }
}

}  // namespace mul

#endif  // MUL_BASE_OCCASIONAL_HPP_
