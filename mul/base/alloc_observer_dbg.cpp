/*
@file alloc_observer_dbg.cpp

Debug program to print allocation counts after each operation for
std::vector and std::list with ObservedAllocator.
*/

#include <cstdint>
#include <cstdio>
#include <list>
#include <vector>

#include "mul/base/alloc_observer.hpp"

using namespace mul;

template<typename Cnts_t>
void print_cnts(const char *label, const Cnts_t &cnts) {
	printf("%s: [", label);
	bool first = true;
	for (auto x : cnts) {
		if (!first) printf(", ");
		printf("%ld", (long)x);
		first = false;
	}
	printf("]\n");
}

void print_cnt(const char *label, int64_t cnt) {
	printf("%s: %ld\n", label, (long)cnt);
}

void test_vector_blk_cnt() {
	printf("\n=== std::vector with BlkUseCount ===\n");

	typename BlkUseCount<>::Cntr_t v_cnt{};
	BlkUseCount<> bu{&v_cnt};
	ObservedAllocator<int, BlkUseCount<>> a0{bu};

	print_cnt("initial", bu.cnt());
	{
		std::vector<int, ObservedAllocator<int, BlkUseCount<>>> v0(a0);
		print_cnt("after create vector", bu.cnt());

		v0.push_back(1);
		print_cnt("after push_back(1)", bu.cnt());

		v0.push_back(2);
		print_cnt("after push_back(2)", bu.cnt());

		v0.emplace_back(3);
		print_cnt("after emplace_back(3)", bu.cnt());

		v0.reserve(16);
		print_cnt("after reserve(16)", bu.cnt());

		v0.reserve(32);
		print_cnt("after reserve(32)", bu.cnt());

		v0.shrink_to_fit();
		print_cnt("after shrink_to_fit", bu.cnt());

		v0.clear();
		print_cnt("after clear", bu.cnt());
	}
	print_cnt("after destroy", bu.cnt());
}

void test_vector_all_cnt() {
	printf("\n=== std::vector with BlkMemOpsCount ===\n");
	printf("Format: [blk_cnt, mem_use, alloc_ops, free_ops, fail_ops]\n");

	typename BlkMemOpsCount<std::atomic_int64_t>::Cntr_t v_cnt;
	BlkMemOpsCount<std::atomic_int64_t> bu{&v_cnt};
	ObservedAllocator<int, BlkMemOpsCount<std::atomic_int64_t>> a0{bu};

	print_cnts("initial", v_cnt.cnt());
	{
		std::vector<int,
				ObservedAllocator<int, BlkMemOpsCount<std::atomic_int64_t>>>
			v0(a0);
		print_cnts("after create vector", v_cnt.cnt());

		v0.push_back(1);
		print_cnts("after push_back(1)", v_cnt.cnt());

		v0.push_back(2);
		print_cnts("after push_back(2)", v_cnt.cnt());

		v0.emplace_back(3);
		print_cnts("after emplace_back(3)", v_cnt.cnt());

		v0.reserve(16);
		print_cnts("after reserve(16)", v_cnt.cnt());

		v0.reserve(32);
		print_cnts("after reserve(32)", v_cnt.cnt());

		v0.shrink_to_fit();
		print_cnts("after shrink_to_fit", v_cnt.cnt());

		v0.clear();
		print_cnts("after clear", v_cnt.cnt());
	}
	print_cnts("after destroy", v_cnt.cnt());
}

void test_list_blk_cnt() {
	printf("\n=== std::list with BlkUseCount ===\n");

	typename BlkUseCount<>::Cntr_t v_cnt{};
	BlkUseCount<> bu{&v_cnt};
	ObservedAllocator<int, BlkUseCount<>> a0{bu};

	print_cnt("initial", bu.cnt());
	{
		std::list<int, ObservedAllocator<int, BlkUseCount<>>> l0(a0);
		print_cnt("after create list", bu.cnt());

		l0.push_back(1);
		print_cnt("after push_back(1)", bu.cnt());

		l0.push_back(2);
		print_cnt("after push_back(2)", bu.cnt());

		l0.emplace_back(3);
		print_cnt("after emplace_back(3)", bu.cnt());

		l0.push_front(0);
		print_cnt("after push_front(0)", bu.cnt());

		l0.resize(8);
		print_cnt("after resize(8)", bu.cnt());

		l0.resize(16);
		print_cnt("after resize(16)", bu.cnt());

		l0.clear();
		print_cnt("after clear", bu.cnt());
	}
	print_cnt("after destroy", bu.cnt());
}

void test_list_all_cnt() {
	printf("\n=== std::list with BlkMemOpsCount ===\n");
	printf("Format: [blk_cnt, mem_use, alloc_ops, free_ops, fail_ops]\n");

	typename BlkMemOpsCount<std::atomic_int64_t>::Cntr_t v_cnt;
	BlkMemOpsCount<std::atomic_int64_t> bu{&v_cnt};
	ObservedAllocator<int, BlkMemOpsCount<std::atomic_int64_t>> a0{bu};

	print_cnts("initial", v_cnt.cnt());
	{
		std::list<int,
				ObservedAllocator<int, BlkMemOpsCount<std::atomic_int64_t>>>
			l0(a0);
		print_cnts("after create list", v_cnt.cnt());

		l0.push_back(1);
		print_cnts("after push_back(1)", v_cnt.cnt());

		l0.push_back(2);
		print_cnts("after push_back(2)", v_cnt.cnt());

		l0.emplace_back(3);
		print_cnts("after emplace_back(3)", v_cnt.cnt());

		l0.push_front(0);
		print_cnts("after push_front(0)", v_cnt.cnt());

		l0.resize(8);
		print_cnts("after resize(8)", v_cnt.cnt());

		l0.resize(16);
		print_cnts("after resize(16)", v_cnt.cnt());

		l0.clear();
		print_cnts("after clear", v_cnt.cnt());
	}
	print_cnts("after destroy", v_cnt.cnt());
}

int main() {
	printf("sizeof(int) = %zu\n", sizeof(int));
	printf("sizeof(void*) = %zu\n", sizeof(void*));

	test_vector_blk_cnt();
	test_vector_all_cnt();
	test_list_blk_cnt();
	test_list_all_cnt();

	return 0;
}
