/**
@file mutable.hpp

Interfaces for string mutation and runtime-mutable shared state.

@ingroup mulBase

*/

#ifndef MUL_BASE_OBJ_MUTABLE_HPP_
#define MUL_BASE_OBJ_MUTABLE_HPP_

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "mul/base/annotations.h"
#include "mul/base/spinlock.hpp"

namespace mul {

namespace _rt_mutable {

template<class T>
class SharedPtrSlot {
#ifdef __GLIBCXX__
	std::atomic<std::shared_ptr<T>> p_;

public:
	explicit SharedPtrSlot(std::shared_ptr<T> p) : p_{std::move(p)}
	{}

	void store(std::shared_ptr<T> p) {
		p_.store(std::move(p), std::memory_order_release);
	}

	std::shared_ptr<T> load() const {
		return p_.load(std::memory_order_acquire);
	}
#else
	mutable SpinLock spin_;
	std::shared_ptr<T> p_;

public:
	explicit SharedPtrSlot(std::shared_ptr<T> p) : p_{std::move(p)}
	{}

	void store(std::shared_ptr<T> p) {
		std::lock_guard lk{spin_};
		p_ = std::move(p);
	}

	std::shared_ptr<T> load() const {
		std::lock_guard lk{spin_};
		return p_;
	}
#endif
};

}  // namespace _rt_mutable

/// Interface of class that can be "mutated" (updated) via a string_view input.
struct MutableViaStr {
	virtual ~MutableViaStr() = default;

	virtual bool update(const std::string_view &sIn ARG_USE_ONCE,
			std::string& sErr ARG_OUT) = 0;
};

/// Concept; subclass of MutableViaStr.
template<class T>
concept MutableViaStr_c = std::is_base_of_v<MutableViaStr, T>;

/// Concept to check if a type has an upgrade_from() function.
template<class T>
concept HasUpgradeFromFn_c = requires(T x, T *p) {
	{ x.upgrade_from(p) };
};

/// True if the given type T has an upgrade_from() function.
template<typename T>
inline constexpr bool has_upgrade_from_fn_v = HasUpgradeFromFn_c<T>;

/**
Runtime-mutable wrapper for objects of type T.

A "runtime-mutable" object provides a get() method to access the underlying
object, which can be replaced at runtime with another instance of the same
type. The underlying object can be "upgraded" from the old object if the
type supports it.
This is useful for scenarios where we want to update the state of an
object without changing the identity of the object, and not
disrupting ongoing operations.

This is better illustrated in the following usage example:
@code
// A global http processing policy
RtMutable<HttpProcPolicy> httpPolicy;
// process request 1
http_proc_req(req1, httpPolicy.get());
// policy changed (user configuration change etc.)
httpPolicy.replace(newPolicy);
// process request 2
http_proc_req(req2, httpPolicy.get());
// The above 3 operations may happen in different threads in parallel.
@endcode

@tparam T The type of the object to be wrapped.
*/
template<class T>
class RtMutable {
	_rt_mutable::SharedPtrSlot<T> pObj_;

public:
	RtMutable(std::shared_ptr<T> p) : pObj_{p}
	{}

	virtual ~RtMutable() = default;

	inline void replace(std::shared_ptr<T> p) {
		pObj_.store(std::move(p));
	}

	inline std::shared_ptr<T> get() const {
		return pObj_.load();
	}

	RtMutable(const RtMutable&) = delete;
	RtMutable(RtMutable&&) = delete;
	RtMutable &operator=(const RtMutable&) = delete;
	RtMutable &operator=(RtMutable&&) = delete;
};

template<HasUpgradeFromFn_c T>
class RtMutable<T> {
	mutable std::mutex replaceMtx_;
	_rt_mutable::SharedPtrSlot<T> pObj_;

public:
	RtMutable(std::shared_ptr<T> p) : pObj_{p}
	{}

	virtual ~RtMutable() = default;

	inline void replace(std::shared_ptr<T> p) EXCL_LOCK(replaceMtx_) {
		std::lock_guard lk{replaceMtx_};
		auto old = pObj_.load();
		if (old) {
			p->upgrade_from(old.get());
		}
		pObj_.store(std::move(p));
	}

	inline std::shared_ptr<T> get() const {
		return pObj_.load();
	}

	RtMutable(const RtMutable&) = delete;
	RtMutable(RtMutable&&) = delete;
	RtMutable &operator=(const RtMutable&) = delete;
	RtMutable &operator=(RtMutable&&) = delete;
};

template<class T>
struct DummyUpgradeFrom {
	void upgrade_from(T*){}
};

}  // namespace mul

#endif  // MUL_BASE_OBJ_MUTABLE_HPP_
