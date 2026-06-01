/**
@file semaphore.hpp

@brief Classic semaphore in C++.

@ingroup mulBase
*/

#ifndef MUL_BASE_SEMAPHORE_HPP_
#define MUL_BASE_SEMAPHORE_HPP_

#include <condition_variable>
#include <mutex>

#include "mul/base/defs.hpp"
//#include "mul/base/annotations.h"

// @todo more efficient implementation using atomic?

namespace mul {

/// Implementing classic semaphore semantics.
class Sem {
  std::mutex mtx_;
  std::condition_variable cv_;
  int count_;

  NO_COPY_ASSIGN_MV(Sem);

public:
  explicit Sem(int count = 0) : count_(count) {}

  /// Signal operation.
  inline void post() EXCL_LOCK(mtx_) {
    {
      std::lock_guard<std::mutex> lock(mtx_);
      count_++;
    }
    cv_.notify_one();
  }

  /// Wait operation.
  inline void wait() EXCL_LOCK(mtx_) {
    std::unique_lock<std::mutex> lock(mtx_);
    while (count_ == 0) { cv_.wait(lock); }
    count_--;
  }

  /// Non-blocking try-wait.
  /// @return true if decremented, false if count was 0.
  inline bool try_wait() EXCL_LOCK(mtx_) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (count_ > 0) { count_--; return true; }
    return false;
  }
};

/// Binary semaphore.
class BinSem {
  std::mutex mtx_;
  std::condition_variable cv_;
  int count_ XLOCK_BY(mtx_);

  NO_COPY_ASSIGN_MV(BinSem);

public:
  explicit BinSem(bool unlocked = false) : count_(unlocked ? 1 : 0) {}

  /// Signal operation.
  /// @note NO_TSA needed because std::lock_guard is not annotated for TSA
  inline void post() EXCL_LOCK(mtx_) NO_TSA {
    {
      std::lock_guard<std::mutex> lock(mtx_);
      ++count_;
    }
    cv_.notify_one();
  }

  /// Wait operation.
  /// @note NO_TSA needed because std::unique_lock is not annotated for TSA.
  ///       unique_lock required for condition_variable::wait().
  inline void wait() EXCL_LOCK(mtx_) NO_TSA {
    std::unique_lock<std::mutex> lock(mtx_);
    while (count_ == 0) { cv_.wait(lock); }
    count_ = 0;
  }
};

}  // namespace mul

#endif  // MUL_BASE_SEMAPHORE_HPP_
