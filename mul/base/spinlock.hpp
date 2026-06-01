/**
@file spinlock.hpp

Small standard-atomic lock helpers.

@ingroup mulBase

*/

#ifndef MUL_BASE_SPINLOCK_HPP_
#define MUL_BASE_SPINLOCK_HPP_

#include <atomic>

namespace mul {

class SpinLock {
	std::atomic_flag flag_ = ATOMIC_FLAG_INIT;

public:
	void lock() noexcept {
		while (flag_.test_and_set(std::memory_order_acquire)) {}
	}

	void unlock() noexcept {
		flag_.clear(std::memory_order_release);
	}
};

class WaitSpinLock {
	std::atomic_flag flag_ = ATOMIC_FLAG_INIT;

public:
	void lock() noexcept {
		while (flag_.test_and_set(std::memory_order_acquire)) {
			flag_.wait(true, std::memory_order_relaxed);
		}
	}

	void unlock() noexcept {
		flag_.clear(std::memory_order_release);
		flag_.notify_one();
	}
};

}  // namespace mul

#endif  // MUL_BASE_SPINLOCK_HPP_
