/**
@file pool_alloc.hpp

@brief Pool memory allocator with std::allocator-style interface.

Pre-allocates a block of N slots; overflow allocations are individually
allocated via ::operator new. Uses an intrusive free list in freed slot memory.
Configurable lock type (mul::NoLock by default, std::mutex for thread safety).

@ingroup mulBase
*/

#ifndef MUL_BASE_POOL_ALLOC_HPP_
#define MUL_BASE_POOL_ALLOC_HPP_

#include <algorithm>
#include <cstddef>
#include <mutex>
#include <new>

#include "mul/base/defs.hpp"
#include "mul/base/passert.h"

namespace mul {

template <typename T, typename Lock_t = NoLock, std::size_t PreAllocCnt = 1024>
class PoolAlloc {
	NO_COPY_ASSIGN_MV_T(PoolAlloc, T, Lock_t);

	struct FreeNode {
		FreeNode *next;
	};

	static constexpr std::size_t kSlotSz =
			std::max(sizeof(T), sizeof(FreeNode));
	static constexpr std::size_t kSlotAlign = alignof(T);

	std::size_t preallocCnt_;
	char *block_;
	FreeNode *freeList_;
	std::size_t freeCnt_;
	Lock_t lock_;

public:
	using value_type = T;

	explicit PoolAlloc(std::size_t prealloc = PreAllocCnt)
		: preallocCnt_{prealloc}, block_{nullptr}, freeList_{nullptr},
		freeCnt_{0}
	{
		if (prealloc > 0) {
			block_ = static_cast<char*>(
				::operator new(kSlotSz * prealloc,
					std::align_val_t{kSlotAlign}));

			// Chain all slots into free list.
			for (std::size_t i = 0; i < prealloc; ++i) {
				auto *node = reinterpret_cast<FreeNode*>(
					block_ + i * kSlotSz);
				node->next = freeList_;
				freeList_ = node;
			}
			freeCnt_ = prealloc;
		}
	}

	~PoolAlloc() {
		// Walk free list: delete overflow-allocated slots (those outside
		// the pre-allocated block range).
		const char *blockEnd = block_ + kSlotSz * preallocCnt_;
		FreeNode *node = freeList_;
		while (node) {
			FreeNode *next = node->next;
			if (!in_block(reinterpret_cast<char*>(node), blockEnd)) {
				::operator delete(node, kSlotSz,
					std::align_val_t{kSlotAlign});
			}
			node = next;
		}

		// Free the pre-allocated block.
		if (block_) {
			::operator delete(block_, kSlotSz * preallocCnt_,
				std::align_val_t{kSlotAlign});
		}
	}

	/// Allocate one slot. n must be 1; returns nullptr otherwise.
	T* allocate(std::size_t n) {
		if (n != 1) {
			return nullptr;
		}

		std::lock_guard<Lock_t> lk(lock_);

		if (freeList_) {
			FreeNode *node = freeList_;
			freeList_ = node->next;
			--freeCnt_;
			return reinterpret_cast<T*>(node);
		}

		// Overflow: allocate a new slot.
		return static_cast<T*>(
			::operator new(kSlotSz, std::align_val_t{kSlotAlign}));
	}

	/// Return one slot to the free list. n must be 1.
	void deallocate(T* p, std::size_t n) noexcept {
		MUL_DASSERT_MSG(n == 1, "deallocate: n must be 1, got %zu", n);

		std::lock_guard<Lock_t> lk(lock_);

		auto *node = reinterpret_cast<FreeNode*>(p);
		node->next = freeList_;
		freeList_ = node;
		++freeCnt_;
	}

	/// Number of slots initially pre-allocated.
	std::size_t prealloc_cnt() const noexcept { return preallocCnt_; }

	/// Current number of slots on the free list.
	std::size_t free_cnt() const noexcept { return freeCnt_; }

private:

	bool in_block(const char *p, const char *blockEnd) const noexcept {
		return block_ && p >= block_ && p < blockEnd;
	}
};

}  // namespace mul

#endif  // MUL_BASE_POOL_ALLOC_HPP_
