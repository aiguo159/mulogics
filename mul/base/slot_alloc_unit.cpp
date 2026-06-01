/**
@file slot_alloc_unit.cpp

Unit tests for SlotAlloc.
*/

#include "mul/base/slot_alloc.hpp"

#include <gtest/gtest.h>
#include <thread>
#include <vector>
#include <set>
#include <mutex>

using mul::SlotAlloc;

TEST(SlotAllocTest, BasicAllocRelease) {
	SlotAlloc<64> alloc;

	int id1 = alloc.alloc();
	EXPECT_GE(id1, 0);
	EXPECT_LT(id1, 64);
	EXPECT_TRUE(alloc.is_allocated(id1));
	EXPECT_EQ(alloc.count(), 1);

	int id2 = alloc.alloc();
	EXPECT_GE(id2, 0);
	EXPECT_LT(id2, 64);
	EXPECT_NE(id1, id2);
	EXPECT_EQ(alloc.count(), 2);

	alloc.release(id1);
	EXPECT_FALSE(alloc.is_allocated(id1));
	EXPECT_TRUE(alloc.is_allocated(id2));
	EXPECT_EQ(alloc.count(), 1);

	alloc.release(id2);
	EXPECT_EQ(alloc.count(), 0);
}

TEST(SlotAllocTest, AllocAll64) {
	SlotAlloc<64> alloc;
	std::set<int> allocated;

	// Allocate all 64 slots
	for (int i = 0; i < 64; ++i) {
		int id = alloc.alloc();
		EXPECT_GE(id, 0) << "Failed at iteration " << i;
		EXPECT_LT(id, 64);
		EXPECT_EQ(allocated.count(id), 0u) << "Duplicate ID: " << id;
		allocated.insert(id);
	}

	EXPECT_EQ(alloc.count(), 64);
	EXPECT_EQ(alloc.free_count(), 0);

	// Should fail - no slots available
	int id = alloc.alloc();
	EXPECT_EQ(id, -1);

	// Release one and reallocate
	alloc.release(15);
	EXPECT_EQ(alloc.free_count(), 1);
	id = alloc.alloc();
	EXPECT_EQ(id, 15);
}

TEST(SlotAllocTest, AllocAll128) {
	SlotAlloc<128> alloc;

	for (int i = 0; i < 128; ++i) {
		int id = alloc.alloc();
		EXPECT_GE(id, 0);
		EXPECT_LT(id, 128);
	}

	EXPECT_EQ(alloc.count(), 128);
	EXPECT_EQ(alloc.alloc(), -1);
}

TEST(SlotAllocTest, Reset) {
	SlotAlloc<64> alloc;

	for (int i = 0; i < 32; ++i) {
		alloc.alloc();
	}
	EXPECT_EQ(alloc.count(), 32);

	alloc.reset();
	EXPECT_EQ(alloc.count(), 0);

	// Can allocate again
	int id = alloc.alloc();
	EXPECT_GE(id, 0);
}

TEST(SlotAllocTest, InvalidRelease) {
	SlotAlloc<64> alloc;

	// Should not crash on invalid IDs
	alloc.release(-1);
	alloc.release(64);
	alloc.release(100);

	EXPECT_EQ(alloc.count(), 0);
}

TEST(SlotAllocTest, IsAllocatedBounds) {
	SlotAlloc<64> alloc;

	EXPECT_FALSE(alloc.is_allocated(-1));
	EXPECT_FALSE(alloc.is_allocated(64));
	EXPECT_FALSE(alloc.is_allocated(100));

	int id = alloc.alloc();
	EXPECT_TRUE(alloc.is_allocated(id));
}

TEST(SlotAllocTest, ThreadSafety) {
	constexpr int kNumSlots = 256;
	constexpr int kNumThreads = 8;
	constexpr int kOpsPerThread = 10000;

	SlotAlloc<kNumSlots> alloc;
	std::mutex mtx;
	std::set<int> global_allocated;
	std::atomic<int> alloc_failures{0};
	std::atomic<int> successful_allocs{0};

	auto worker = [&](int thread_id) {
		std::vector<int> my_ids;
		my_ids.reserve(kNumSlots / kNumThreads);

		for (int i = 0; i < kOpsPerThread; ++i) {
			if (i % 3 != 2 || my_ids.empty()) {
				// Allocate
				int id = alloc.alloc();
				if (id >= 0) {
					my_ids.push_back(id);
					successful_allocs.fetch_add(1, std::memory_order_relaxed);
				} else {
					alloc_failures.fetch_add(1, std::memory_order_relaxed);
				}
			} else {
				// Release random one
				int idx = i % my_ids.size();
				alloc.release(my_ids[idx]);
				my_ids.erase(my_ids.begin() + idx);
			}
		}

		// Release remaining
		for (int id : my_ids) {
			alloc.release(id);
		}
	};

	std::vector<std::thread> threads;
	for (int t = 0; t < kNumThreads; ++t) {
		threads.emplace_back(worker, t);
	}

	for (auto& t : threads) {
		t.join();
	}

	// All slots should be free
	EXPECT_EQ(alloc.count(), 0);
	EXPECT_GT(successful_allocs.load(), 0);
}

TEST(SlotAllocTest, ConcurrentAllocRelease) {
	constexpr int kNumSlots = 64;
	constexpr int kNumThreads = 4;

	SlotAlloc<kNumSlots> alloc;
	std::atomic<bool> start{false};
	std::atomic<int> total_allocated{0};

	auto worker = [&]() {
		while (!start.load(std::memory_order_acquire)) {
			std::this_thread::yield();
		}

		std::vector<int> ids;
		// Try to allocate all
		for (int i = 0; i < kNumSlots; ++i) {
			int id = alloc.alloc();
			if (id >= 0) {
				ids.push_back(id);
			}
		}

		total_allocated.fetch_add(ids.size(), std::memory_order_relaxed);

		// Release all
		for (int id : ids) {
			alloc.release(id);
		}
	};

	std::vector<std::thread> threads;
	for (int t = 0; t < kNumThreads; ++t) {
		threads.emplace_back(worker);
	}

	start.store(true, std::memory_order_release);

	for (auto& t : threads) {
		t.join();
	}

	EXPECT_EQ(alloc.count(), 0);
	// Total allocations across all threads should be at least kNumSlots
	// (each slot allocated at least once)
	EXPECT_GE(total_allocated.load(), kNumSlots);
}
