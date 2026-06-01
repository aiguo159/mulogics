/**
@file pool_alloc_unit.cpp

Unit tests for PoolAlloc.
*/

#include "mul/base/pool_alloc.hpp"

#include <gtest/gtest.h>
#include <mutex>
#include <thread>
#include <vector>

using mul::PoolAlloc;

TEST(PoolAllocTest, DefaultConstruct) {
	PoolAlloc<int> alloc;
	EXPECT_EQ(alloc.prealloc_cnt(), 1024u);
	EXPECT_EQ(alloc.free_cnt(), 1024u);
}

TEST(PoolAllocTest, PreallocConstruct) {
	PoolAlloc<int> alloc(10);
	EXPECT_EQ(alloc.prealloc_cnt(), 10u);
	EXPECT_EQ(alloc.free_cnt(), 10u);
}

TEST(PoolAllocTest, AllocDealloc) {
	PoolAlloc<int> alloc(4);

	int *p1 = alloc.allocate(1);
	ASSERT_NE(p1, nullptr);
	EXPECT_EQ(alloc.free_cnt(), 3u);

	*p1 = 42;
	EXPECT_EQ(*p1, 42);

	alloc.deallocate(p1, 1);
	EXPECT_EQ(alloc.free_cnt(), 4u);
}

TEST(PoolAllocTest, AllocMultiple) {
	PoolAlloc<int> alloc(4);

	int *p1 = alloc.allocate(1);
	int *p2 = alloc.allocate(1);
	int *p3 = alloc.allocate(1);
	int *p4 = alloc.allocate(1);

	EXPECT_EQ(alloc.free_cnt(), 0u);

	// All pointers should be distinct.
	EXPECT_NE(p1, p2);
	EXPECT_NE(p1, p3);
	EXPECT_NE(p1, p4);
	EXPECT_NE(p2, p3);
	EXPECT_NE(p2, p4);
	EXPECT_NE(p3, p4);

	alloc.deallocate(p1, 1);
	alloc.deallocate(p2, 1);
	alloc.deallocate(p3, 1);
	alloc.deallocate(p4, 1);

	EXPECT_EQ(alloc.free_cnt(), 4u);
}

TEST(PoolAllocTest, OverflowAlloc) {
	PoolAlloc<int> alloc(2);

	int *p1 = alloc.allocate(1);
	int *p2 = alloc.allocate(1);
	EXPECT_EQ(alloc.free_cnt(), 0u);

	// Overflow allocation.
	int *p3 = alloc.allocate(1);
	ASSERT_NE(p3, nullptr);
	*p3 = 99;
	EXPECT_EQ(*p3, 99);

	alloc.deallocate(p3, 1);
	alloc.deallocate(p2, 1);
	alloc.deallocate(p1, 1);
}

TEST(PoolAllocTest, AllocNNot1ReturnsNull) {
	PoolAlloc<int> alloc(4);
	EXPECT_EQ(alloc.allocate(0), nullptr);
	EXPECT_EQ(alloc.allocate(2), nullptr);
}

TEST(PoolAllocTest, NoPrealloc) {
	PoolAlloc<int> alloc(0);

	// All allocations are overflow.
	int *p1 = alloc.allocate(1);
	int *p2 = alloc.allocate(1);
	ASSERT_NE(p1, nullptr);
	ASSERT_NE(p2, nullptr);
	EXPECT_NE(p1, p2);

	alloc.deallocate(p1, 1);
	alloc.deallocate(p2, 1);
}

TEST(PoolAllocTest, ReuseFromFreeList) {
	PoolAlloc<int> alloc(4);

	int *p1 = alloc.allocate(1);
	alloc.deallocate(p1, 1);

	// Should reuse the same slot (LIFO free list).
	int *p2 = alloc.allocate(1);
	EXPECT_EQ(p1, p2);

	alloc.deallocate(p2, 1);
}

struct LargeObj {
	int data[16];
};

TEST(PoolAllocTest, LargeObject) {
	PoolAlloc<LargeObj> alloc(2);

	LargeObj *p = alloc.allocate(1);
	ASSERT_NE(p, nullptr);
	p->data[0] = 1;
	p->data[15] = 2;
	EXPECT_EQ(p->data[0], 1);
	EXPECT_EQ(p->data[15], 2);

	alloc.deallocate(p, 1);
}

TEST(PoolAllocTest, WithMutex) {
	PoolAlloc<int, std::mutex> alloc(4);

	int *p = alloc.allocate(1);
	*p = 123;
	EXPECT_EQ(*p, 123);
	alloc.deallocate(p, 1);
}

TEST(PoolAllocTest, ThreadSafety) {
	constexpr int kPrealloc = 64;
	constexpr int kNumThreads = 4;
	constexpr int kOpsPerThread = 1000;

	PoolAlloc<int, std::mutex> alloc(kPrealloc);

	auto worker = [&]() {
		std::vector<int*> ptrs;
		ptrs.reserve(16);

		for (int i = 0; i < kOpsPerThread; ++i) {
			if (i % 3 != 2 || ptrs.empty()) {
				int *p = alloc.allocate(1);
				*p = i;
				ptrs.push_back(p);
			} else {
				int *p = ptrs.back();
				ptrs.pop_back();
				alloc.deallocate(p, 1);
			}
		}

		// Return all.
		for (int *p : ptrs) {
			alloc.deallocate(p, 1);
		}
	};

	std::vector<std::thread> threads;
	for (int t = 0; t < kNumThreads; ++t) {
		threads.emplace_back(worker);
	}

	for (auto &t : threads) {
		t.join();
	}
}
