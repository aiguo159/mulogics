/*
@file occasional_unit.cpp

*/

#include "mul/base/occasional.hpp"

#include "mul/base/unit.h"

#include <thread>
#include <vector>

using namespace mul;

static int once_only_num = 0;

void do_once_f0()
{
	static OnceOnly oc;
	if (oc()) {++once_only_num;};
}

void add(int &dst, int inc)
{
	dst += inc;
}

TEST_FN(occasional, once, eMulUtContinueOnFail, {
	do_once_f0();
	TEST_EQ(1, once_only_num);
	do_once_f0();
	TEST_EQ(1, once_only_num);
	do_once_f0();
	TEST_EQ(1, once_only_num);

	OnceOnly oc;
	int nx = 92;
	do_once(oc, add, nx, 101);
	TEST_EQ(193, nx);
	do_once(oc, add, nx, 101);
	TEST_EQ(193, nx);

	do_once<"abc", 1>(add, nx, 10);
	TEST_EQ(203, nx);
	do_once<"abc", 1>(add, nx, 10);
	TEST_EQ(203, nx);
	do_once<"xyz", 1>(add, nx, 10);
	TEST_EQ(213, nx);
	do_once<"xyz", 1>(add, nx, 10);
	TEST_EQ(213, nx);
	do_once<"abc", 2>(add, nx, 10);
	TEST_EQ(223, nx);
	do_once<"abc", 2>(add, nx, 10);
	TEST_EQ(223, nx);
})

TEST_FN(occasional, FirstN, eMulUtContinueOnFail, {
	FirstN<> f5(5);
	int cnt = 0;
	for (int i = 0; i < 100; ++i) {
		if (f5()) { ++cnt; }
	}
	TEST_EQ(5, cnt);
})

TEST_FN(occasional, Every2, eMulUtContinueOnFail, {
	OnceEvery2<> e2;
	for (int i = 0; i < 1000; ++i) {
		// e2 starts at 1. fetch_add returns 1. is_even(1) == false.
		// Next returns 2. is_even(2) == true.
		TEST_FALSE(e2());
		TEST_TRUE(e2());
	}
})

TEST_FN(occasional, multithread, eMulUtContinueOnFail, {
	const int numThreads = 8;
	const int iterations = 10000;
	
	std::atomic<int> onceHits{0};
	std::atomic<int> every5Hits{0};
	std::atomic<int> first3Hits{0};
	std::atomic<int> after10Hits{0};

	OnceOnly onceCtl;
	OnceEveryN<> every5Ctl(5);
	FirstN<> first3Ctl(3);
	AfterN<> after10Ctl(10);

	auto worker = [&]() {
		for (int i = 0; i < iterations; ++i) {
			if (onceCtl()) { onceHits.fetch_add(1, std::memory_order_relaxed); }
			if (every5Ctl()) { every5Hits.fetch_add(1, std::memory_order_relaxed); }
			if (first3Ctl()) { first3Hits.fetch_add(1, std::memory_order_relaxed); }
			if (after10Ctl()) { after10Hits.fetch_add(1, std::memory_order_relaxed); }
		}
	};

	std::vector<std::thread> threads;
	for (int i = 0; i < numThreads; ++i) {
		threads.emplace_back(worker);
	}
	
	for (auto& t : threads) {
		t.join();
	}

	const int totalHits = numThreads * iterations;
	
	TEST_EQ(1, onceHits.load());
	TEST_EQ(totalHits / 5, every5Hits.load());
	TEST_EQ(3, first3Hits.load());
	TEST_EQ(totalHits - 10, after10Hits.load());
})


TEST_FN(occasional, singleThread, eMulUtContinueOnFail, {
	const int iterations = 100;
	
	int onceHits = 0;
	int every5Hits = 0;
	int first3Hits = 0;
	int after10Hits = 0;

	OnceOnlySt onceCtl;
	OnceEveryNSt every5Ctl(5);
	FirstNSt first3Ctl(3);
	AfterNSt after10Ctl(10);

	for (int i = 0; i < iterations; ++i) {
		if (onceCtl()) { onceHits++; }
		if (every5Ctl()) { every5Hits++; }
		if (first3Ctl()) { first3Hits++; }
		if (after10Ctl()) { after10Hits++; }
	}

	TEST_EQ(1, onceHits);
	TEST_EQ(iterations / 5, every5Hits);
	TEST_EQ(3, first3Hits);
	TEST_EQ(iterations - 10, after10Hits);
})
