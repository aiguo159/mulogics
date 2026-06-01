/**
@file slot_alloc.hpp

@brief Thread-safe slot ID allocator.

Allocates IDs from a fixed range [0, N-1] using a bitmap.

@ingroup mulBase
*/

#ifndef MUL_BASE_SLOT_ALLOC_HPP_
#define MUL_BASE_SLOT_ALLOC_HPP_

#include <atomic>
#include <cstdint>
#include <type_traits>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace mul {

/**
Thread-safe slot ID allocator.

Allocates IDs from a fixed range [0, N-1] using atomic bitmap operations.
Uses lock-free CAS for thread safety.

@tparam N Number of slots. Must be a power-of-2 multiple of 64 (64, 128, 256, ...).

Example:
@code
	SlotAlloc<64> alloc;
	int id1 = alloc.alloc();  // Returns 0..63, or -1 if full
	int id2 = alloc.alloc();
	alloc.release(id1);       // Free slot for reuse
@endcode
*/
template<int N>
class SlotAlloc {
	static_assert(N >= 64, "N must be at least 64");
	static_assert((N & (N - 1)) == 0, "N must be a power of 2");
	static_assert((N % 64) == 0, "N must be a multiple of 64");

public:
	static constexpr int kNumSlots = N;
	static constexpr int kBitsPerWord = 64;
	static constexpr int kNumWords = N / kBitsPerWord;

	SlotAlloc() noexcept {
		for (int i = 0; i < kNumWords; ++i) {
			bitmap_[i].store(0, std::memory_order_relaxed);
		}
	}

	/// Allocate a slot ID.
	/// @return Allocated ID in [0, N-1], or -1 if no slots available.
	int alloc() noexcept {
		// Try each word in the bitmap
		for (int w = 0; w < kNumWords; ++w) {
			uint64_t old_val = bitmap_[w].load(std::memory_order_relaxed);

			while (old_val != ~0ULL) {
				// Find first zero bit
				int bit = find_first_zero(old_val);
				uint64_t new_val = old_val | (1ULL << bit);

				if (bitmap_[w].compare_exchange_weak(
						old_val, new_val,
						std::memory_order_acq_rel,
						std::memory_order_relaxed)) {
					return w * kBitsPerWord + bit;
				}
				// CAS failed, old_val is updated, retry
			}
		}
		return -1;  // All slots in use
	}

	/// Release a previously allocated slot ID.
	/// @param id The slot ID to release. Must be in [0, N-1].
	void release(int id) noexcept {
		if (id < 0 || id >= N) {
			return;  // Invalid ID
		}

		int w = id / kBitsPerWord;
		int bit = id % kBitsPerWord;
		bitmap_[w].fetch_and(~(1ULL << bit), std::memory_order_acq_rel);
	}

	/// Check if a slot is allocated.
	/// @param id The slot ID to check.
	/// @return true if allocated, false if free or invalid.
	bool is_allocated(int id) const noexcept {
		if (id < 0 || id >= N) {
			return false;
		}
		int w = id / kBitsPerWord;
		int bit = id % kBitsPerWord;
		return (bitmap_[w].load(std::memory_order_acquire) & (1ULL << bit)) != 0;
	}

	/// Get number of allocated slots.
	/// @return Count of currently allocated slots.
	int count() const noexcept {
		int total = 0;
		for (int w = 0; w < kNumWords; ++w) {
			total += popcount(bitmap_[w].load(std::memory_order_relaxed));
		}
		return total;
	}

	/// Get number of free slots.
	int free_count() const noexcept {
		return N - count();
	}

	/// Reset all slots to free.
	void reset() noexcept {
		for (int w = 0; w < kNumWords; ++w) {
			bitmap_[w].store(0, std::memory_order_release);
		}
	}

private:
	std::atomic<uint64_t> bitmap_[kNumWords];

	/// Find index of first zero bit (0-63).
	static int find_first_zero(uint64_t val) noexcept {
		// Invert and find first set bit
		uint64_t inv = ~val;
#if defined(__GNUC__) || defined(__clang__)
		return __builtin_ctzll(inv);
#elif defined(_MSC_VER)
		unsigned long idx;
		_BitScanForward64(&idx, inv);
		return static_cast<int>(idx);
#else
		// Fallback: 64-bit de Bruijn
		static constexpr int debruijn[64] = {
			 0,  1,  2, 53,  3,  7, 54, 27,  4, 38, 41,  8, 34, 55, 48, 28,
			62,  5, 39, 46, 44, 42, 22,  9, 24, 35, 59, 56, 49, 18, 29, 11,
			63, 52,  6, 26, 37, 40, 33, 47, 61, 45, 43, 21, 23, 58, 17, 10,
			51, 25, 36, 32, 60, 20, 57, 16, 50, 31, 19, 15, 30, 14, 13, 12,
		};
		return debruijn[((inv & -inv) * 0x022fdd63cc95386dULL) >> 58];
#endif
	}

	/// Population count (number of 1 bits).
	static int popcount(uint64_t val) noexcept {
#if defined(__GNUC__) || defined(__clang__)
		return __builtin_popcountll(val);
#else
		// Fallback: Brian Kernighan's algorithm
		int count = 0;
		while (val) {
			val &= val - 1;
			++count;
		}
		return count;
#endif
	}
};

}  // namespace mul

#endif  // MUL_BASE_SLOT_ALLOC_HPP_
