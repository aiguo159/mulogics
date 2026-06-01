#include "mul/base/spinlock.hpp"

#include <atomic>
#include <mutex>
#include <thread>

#include "mul/base/unit.h"

using namespace mul;

namespace {

template<class Lock_t>
void inc_with_lock(Lock_t &lock, int &cnt)
{
	std::lock_guard lk{lock};
	++cnt;
}

}  // namespace

TEST_FN(SpinLock, ops, eMulUtContinueOnFail, {
	SpinLock lock;
	int cnt = 0;
	inc_with_lock(lock, cnt);
	TEST_EQ(cnt, 1);
})

TEST_FN(WaitSpinLock, ops, eMulUtContinueOnFail, {
	WaitSpinLock lock;
	int cnt = 0;
	std::atomic<bool> ready{false};

	lock.lock();
	std::thread th{[&] {
		ready.store(true, std::memory_order_release);
		inc_with_lock(lock, cnt);
	}};

	while (!ready.load(std::memory_order_acquire)) {}
	TEST_EQ(cnt, 0);
	lock.unlock();
	th.join();
	TEST_EQ(cnt, 1);
})
