/*
@file alloc_observer_unit.cpp

*/

#include <cstdint>
#include <list>
#include <new>
#include <vector>

#include "mul/base/alloc_observer.hpp"
#include "mul/base/non_atomic.hpp"
#include "mul/base/unit.h"

using namespace mul;

template<typename T>
struct ThrowingAllocator {
	using value_type = T;

	ThrowingAllocator() = default;

	template<typename U>
	ThrowingAllocator(const ThrowingAllocator<U>&) {}

	[[nodiscard]] T *allocate(std::size_t /* n */) {
		throw std::bad_alloc{};
	}

	void deallocate(T * /* p */, std::size_t /* n */) noexcept {}

	template<typename U> struct rebind {
		using other = ThrowingAllocator<U>;
	};
};

TEST_FN(CountingAllocObserver, single_cntr_backends, eMulUtContinueOnFail, {
	static_assert(std::is_same_v<
			BlkUseCount<NonAtomic<int64_t>>::Cntr_t, NonAtomic<int64_t>>);
	static_assert(std::is_same_v<
			BlkUseCount<NonAtomic<int64_t>>::Value_t, int64_t>);
	static_assert(std::is_same_v<
			BlkUseCount<std::atomic_int64_t>::Cntr_t, std::atomic_int64_t>);
	static_assert(std::is_same_v<
			BlkUseCount<std::atomic_int64_t>::Value_t, int64_t>);

	typename BlkUseCount<NonAtomic<int64_t>>::Cntr_t nonAtomicCntr{};
	BlkUseCount<NonAtomic<int64_t>> nonAtomicObs{&nonAtomicCntr};
	TEST_EQ(0, nonAtomicObs.cnt());
	nonAtomicObs.on_allocated(3, sizeof(int));
	TEST_EQ(3, nonAtomicObs.cnt());
	TEST_EQ(3, nonAtomicCntr.fetch_sub(2, std::memory_order_relaxed));
	TEST_EQ(1, nonAtomicObs.cnt());
	nonAtomicObs.clr();
	TEST_EQ(0, nonAtomicObs.cnt());

	typename BlkUseCount<std::atomic_int64_t>::Cntr_t atomicCntr{};
	BlkUseCount<std::atomic_int64_t> atomicObs{&atomicCntr};
	TEST_EQ(0, atomicObs.cnt());
	atomicObs.on_allocated(5, sizeof(int));
	TEST_EQ(5, atomicObs.cnt());
	TEST_EQ(5, atomicCntr.fetch_sub(2, std::memory_order_relaxed));
	TEST_EQ(3, atomicObs.cnt());
	atomicObs.clr();
	TEST_EQ(0, atomicObs.cnt());
})

TEST_FN(CountingAllocObserver, arr_cntrs_backends, eMulUtContinueOnFail, {
	using RawCnt_t = BlkMemOpsCount<int64_t>;
	typename RawCnt_t::Cntr_t rawCnt;
	RawCnt_t rawObs{&rawCnt};

	ObservedAllocator<int, RawCnt_t> rawAlloc{rawObs};
	auto rawVals = rawCnt.cnt();
	typename RawCnt_t::Value_t expected{0, 0, 0, 0, 0};
	TEST_ARR_EQ(expected, rawVals, 5);

	int *rawPtr = rawAlloc.allocate(2);
	rawVals = rawCnt.cnt();
	expected = typename RawCnt_t::Value_t{2, 2 * sizeof(int), 1, 0, 0};
	TEST_ARR_EQ(expected, rawVals, 5);
	TEST_EQ(2, rawCnt.cnt_at(RawCnt_t::Action_t::eBlkCntIdx));
	TEST_EQ(2 * sizeof(int), rawCnt.cnt_at(RawCnt_t::Action_t::eByteCntIdx));
	rawAlloc.deallocate(rawPtr, 2);
	rawVals = rawCnt.cnt();
	expected = typename RawCnt_t::Value_t{0, 0, 1, 1, 0};
	TEST_ARR_EQ(expected, rawVals, 5);

	using AtomicCnt_t = BlkMemCount<std::atomic_int64_t>;
	typename AtomicCnt_t::Cntr_t atomicCnt;
	AtomicCnt_t atomicObs{&atomicCnt};
	ObservedAllocator<int, AtomicCnt_t> atomicAlloc{atomicObs};
	int *atomicPtr = atomicAlloc.allocate(3);
	auto atomicVals = atomicCnt.cnt();
	typename AtomicCnt_t::Value_t atomicExpected{3, 3 * sizeof(int)};
	TEST_ARR_EQ(atomicExpected, atomicVals, 2);
	atomicAlloc.deallocate(atomicPtr, 3);
	atomicVals = atomicCnt.cnt();
	atomicExpected = typename AtomicCnt_t::Value_t{0, 0};
	TEST_ARR_EQ(atomicExpected, atomicVals, 2);
})

TEST_FN(CountingAllocObserver, blk_cnt, eMulUtContinueOnFail, {
	typename BlkUseCount<>::Cntr_t v_cnt{};
	BlkUseCount<> bu{&v_cnt};

	mul::ObservedAllocator<int, BlkUseCount<>> a0{bu};
	TEST_EQ(0, bu.cnt());
	int *nx = a0.allocate(1);
	TEST_EQ(1, bu.cnt());
	//std::cout << "v-use: " << v_cnt << "\n";
	a0.deallocate(nx, 1);
	//std::cout << "v-use: " << v_cnt << "\n";
	TEST_EQ(0, bu.cnt());

	nx = a0.allocate(1);
	TEST_EQ(1, bu.cnt());
	int *ny = a0.allocate(1);
	TEST_EQ(2, bu.cnt());
	int *nz = a0.allocate(3);
	TEST_EQ(5, a0.cnt());
	a0.deallocate(ny, 1);
	TEST_EQ(4, bu.cnt());
	a0.deallocate(nz, 3);
	TEST_EQ(1, a0.cnt());
	a0.deallocate(nx, 1);
	TEST_EQ(0, a0.cnt());

	{
		std::vector<int,
				mul::ObservedAllocator<int, BlkUseCount<>>>
			v0(a0);
		v0.push_back(5);
		v0.emplace_back(3);
		v0.reserve(16);
	}
	TEST_EQ(0, bu.cnt());

	mul::ObservedAllocator<int, BlkUseCount<std::atomic_int64_t>> a1{bu};
	TEST_EQ(true, a0 == a1);

	typename BlkUseCount<std::atomic_int64_t>::Cntr_t v2{};
	BlkUseCount<std::atomic_int64_t> b2{&v2};
	mul::ObservedAllocator<int, BlkUseCount<std::atomic_int64_t>> a2{b2};
	TEST_EQ(false, a0 == a2);

#if __cplusplus < 202002L
	TEST_EQ(false, a0 != a1);
	TEST_EQ(true, a0 != a2);
#endif

})

TEST_FN(CountingAllocObserver, blk_cnt_non_atomic, eMulUtContinueOnFail, {
	typename BlkUseCount<NonAtomic<int64_t>>::Cntr_t vCnt{};
	BlkUseCount<NonAtomic<int64_t>> blkUse{&vCnt};

	ObservedAllocator<int, BlkUseCount<NonAtomic<int64_t>>> alloc{blkUse};
	TEST_EQ(0, blkUse.cnt());
	int *p = alloc.allocate(4);
	TEST_EQ(4, blkUse.cnt());
	alloc.deallocate(p, 4);
	TEST_EQ(0, blkUse.cnt());
})

TEST_FN(CountingAllocObserver, default_cnt, eMulUtContinueOnFail, {
	using Count_t = BlkUseCount<NonAtomic<int64_t>>;
	Count_t::clr_default_cnt();

	ObservedAllocator<int, Count_t> alloc;
	TEST_EQ(0, Count_t::default_cnt());
	int *p = alloc.allocate(3);
	TEST_EQ(3, Count_t::default_cnt());
	alloc.deallocate(p, 3);
	TEST_EQ(0, Count_t::default_cnt());

	Count_t::clr_default_cnt();
})

TEST_FN(CountingAllocObserver, blk_mem_count, eMulUtContinueOnFail, {
	typename BlkMemCount<std::atomic_int64_t>::Cntr_t cnt;
	BlkMemCount<std::atomic_int64_t> obs{&cnt};
	ObservedAllocator<int, BlkMemCount<std::atomic_int64_t>> alloc{obs};

	auto vals = cnt.cnt();
	typename BlkMemCount<std::atomic_int64_t>::Value_t expected{0, 0};
	TEST_ARR_EQ(expected, vals, 2);

	int *p = alloc.allocate(4);
	vals = cnt.cnt();
	expected = typename BlkMemCount<std::atomic_int64_t>::Value_t{
			4, 4 * sizeof(int)};
	TEST_ARR_EQ(expected, vals, 2);

	alloc.deallocate(p, 4);
	vals = cnt.cnt();
	expected = typename BlkMemCount<std::atomic_int64_t>::Value_t{0, 0};
	TEST_ARR_EQ(expected, vals, 2);
})

TEST_FN(CountingAllocObserver, alloc_fail, eMulUtContinueOnFail, {
	using Count_t = BlkMemOpsCount<std::atomic_int64_t>;
	typename Count_t::Cntr_t cnt;
	Count_t obs{&cnt};
	ObservedAllocator<int, Count_t, ThrowingAllocator> alloc{obs};

	bool threw = false;
	try {
		(void)alloc.allocate(7);
	} catch (const std::bad_alloc&) {
		threw = true;
	}

	TEST_TRUE(threw);
	auto vals = cnt.cnt();
	typename Count_t::Value_t expected{0, 0, 0, 0, 1};
	TEST_ARR_EQ(expected, vals, 5);
})

TEST_FN(CountingAllocObserver, mem_cnt, eMulUtContinueOnFail, {
	typename MemUseCount<std::atomic_int32_t>::Cntr_t v_cnt{};
	MemUseCount<std::atomic_int32_t> bu{&v_cnt};

	ObservedAllocator<int, MemUseCount<std::atomic_int32_t>> a0{bu};
	TEST_EQ(0, bu.cnt());
	int *nx = a0.allocate(1);
	TEST_EQ(sizeof(int), bu.cnt());
	//std::cout << "m-use: " << v_cnt << "\n";
	a0.deallocate(nx, 1);
	//std::cout << "m-use: " << v_cnt << "\n";
	TEST_EQ(0, bu.cnt());

	nx = a0.allocate(1);
	TEST_EQ(sizeof(int), bu.cnt());
	int *ny = a0.allocate(1);
	TEST_EQ(2 * sizeof(int), bu.cnt());
	int *nz = a0.allocate(3);
	TEST_EQ(5 * sizeof(int), a0.cnt());
	a0.deallocate(ny, 1);
	TEST_EQ(4 * sizeof(int), a0.cnt());
	a0.deallocate(nz, 3);
	TEST_EQ(sizeof(int), a0.cnt());
	a0.deallocate(nx, 1);
	TEST_EQ(0, a0.cnt());

	{
		std::vector<int,
				ObservedAllocator<int, MemUseCount<std::atomic_int32_t>>>
			v0(a0);
		v0.push_back(5);
		v0.emplace_back(3);
		// After 2 elements: count >= 2 * sizeof(int) (impl-specific)
		TEST_TRUE(a0.cnt() >= (int32_t)(2 * sizeof(int)));
		v0.reserve(16);
		// After reserve(16): count >= 16 * sizeof(int)
		TEST_TRUE(a0.cnt() >= (int32_t)(16 * sizeof(int)));
	}
	TEST_EQ(0, a0.cnt());

	{
		std::list<int,
				ObservedAllocator<int, MemUseCount<std::atomic_int32_t>>>
			v0(a0);
		v0.push_back(5);
		// Size of a node (element) in the list: data + 2 pointers.
		int emSz = a0.cnt();
		v0.emplace_back(3);
		//std::cout << a0.cnt() << "\n";
		TEST_EQ(2 * emSz, a0.cnt());
		v0.resize(16);
		//std::cout << a0.cnt() << "\n";
		TEST_EQ(16 * emSz, a0.cnt());
	}

	TEST_EQ(0, a0.cnt());
})

TEST_FN(CountingAllocObserver, all_cnt, eMulUtContinueOnFail, {
	typename BlkMemOpsCount<std::atomic_int64_t>::Cntr_t v_cnt;
	BlkMemOpsCount<std::atomic_int64_t> bu{&v_cnt};

	ObservedAllocator<int, BlkMemOpsCount<std::atomic_int64_t>> a0{bu};
	typename BlkMemOpsCount<std::atomic_int64_t>::Value_t v0{0};
	auto cnts = v_cnt.cnt();

	TEST_ARR_EQ(v0, cnts, 5);
	int *nx = a0.allocate(1);
	cnts = v_cnt.cnt();
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{
			1, sizeof(int), 1, 0, 0};
	TEST_ARR_EQ(v0, cnts, 5);
	a0.deallocate(nx, 1);
	cnts = v_cnt.cnt();
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{0, 0, 1, 1, 0};
	TEST_ARR_EQ(v0, cnts, 5);

	nx = a0.allocate(1);
	cnts = v_cnt.cnt();
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{
			1, sizeof(int), 2, 1, 0};
	TEST_ARR_EQ(v0, cnts, 5);
	int *ny = a0.allocate(1);
	cnts = v_cnt.cnt();
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{
			2, 2 * sizeof(int), 3, 1, 0};
	TEST_ARR_EQ(v0, cnts, 5);
	int *nz = a0.allocate(3);
	cnts = v_cnt.cnt();
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{
			5, 5 * sizeof(int), 4, 1, 0};
	TEST_ARR_EQ(v0, cnts, 5);
	a0.deallocate(ny, 1);
	cnts = v_cnt.cnt();
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{
			4, 4 * sizeof(int), 4, 2, 0};
	TEST_ARR_EQ(v0, cnts, 5);
	a0.deallocate(nz, 3);
	cnts = v_cnt.cnt();
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{
			1, sizeof(int), 4, 3, 0};
	TEST_ARR_EQ(v0, cnts, 5);
	a0.deallocate(nx, 1);
	cnts = v_cnt.cnt();
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{0, 0, 4, 4, 0};
	TEST_ARR_EQ(v0, cnts, 5);

	{
		std::vector<int,
				ObservedAllocator<int, BlkMemOpsCount<std::atomic_int64_t>>>
			vx(a0);
		// Save baseline counts before vector operations
		auto baseline = v_cnt.cnt();
		vx.push_back(5);
		vx.emplace_back(3);
		cnts = v_cnt.cnt();
		// After 2 elements: block count >= 2, mem >= 2*sizeof(int)
		// Alloc ops increased, free ops may or may not (reallocation)
		TEST_TRUE(cnts[0] >= 2);  // block count >= 2
		TEST_TRUE(cnts[1] >= (int64_t)(2 * sizeof(int)));  // mem >= 2*sizeof(int)
		TEST_TRUE(cnts[2] > baseline[2]);  // alloc ops increased
		vx.reserve(16);
		cnts = v_cnt.cnt();
		// After reserve(16): block count >= 16, mem >= 16*sizeof(int)
		TEST_TRUE(cnts[0] >= 16);
		TEST_TRUE(cnts[1] >= (int64_t)(16 * sizeof(int)));
	}

	cnts = v_cnt.cnt();
	// After destruction: block and mem should be 0, alloc == free
	v0 = typename BlkMemOpsCount<std::atomic_int64_t>::Value_t{
			0, 0, cnts[2], cnts[2], 0};
	TEST_ARR_EQ(v0, cnts, 5);

	{
		std::list<int,
				ObservedAllocator<int, BlkMemOpsCount<std::atomic_int64_t>>>
			vx(a0);
		vx.push_back(5);
		// Size of a node (element) in the list: data + 2 pointers.
		unsigned memIdx = BlkMemOpsCount<std::atomic_int64_t>::Action_t
				::CntIdx::eByteCntIdx;
		cnts = v_cnt.cnt();
		int emSz = cnts[memIdx];
		auto allocCnt1 = cnts[2];
		vx.emplace_back(3);
		cnts = v_cnt.cnt();
		// After 2 elements: block count = 2, mem = 2*emSz, alloc ops = allocCnt1 + 1
		TEST_EQ(2, (int)cnts[0]);  // block count
		TEST_EQ(2 * emSz, (int)cnts[1]);  // mem use
		TEST_EQ(allocCnt1 + 1, cnts[2]);  // alloc ops incremented by 1
		vx.resize(16);
		cnts = v_cnt.cnt();
		// After resize to 16: block count = 16, mem = 16*emSz
		TEST_EQ(16, (int)cnts[0]);  // block count
		TEST_EQ(16 * emSz, (int)cnts[1]);  // mem use
	}

	cnts = v_cnt.cnt();
	// After destruction: block and mem should be 0, alloc count == free count
	TEST_EQ(0, (int)cnts[0]);
	TEST_EQ(0, (int)cnts[1]);
	TEST_EQ(cnts[2], cnts[3]);  // alloc count == free count
})

TEST_FN(CountingAllocObserver, use_list, eMulUtContinueOnFail, {
	using MemCnt_t = BlkMemOpsCount<std::atomic_int64_t>;
	typename MemCnt_t::Cntr_t aCnt;
	MemCnt_t mc{&aCnt};

	using MyAlloc_t = ObservedAllocator<int, MemCnt_t>;
	MyAlloc_t a0{mc};

	std::list<int, MyAlloc_t> lx{a0};
	lx.push_back(5);
	lx.push_back(7);
	lx.clear();

	auto cnts = aCnt.cnt();
	TEST_EQ(0, cnts[MemCnt_t::Action_t::eBlkCntIdx]);
	TEST_EQ(0, cnts[MemCnt_t::Action_t::eByteCntIdx]);
	TEST_EQ(cnts[MemCnt_t::Action_t::eAllocOpIdx],
			cnts[MemCnt_t::Action_t::eFreeOpIdx]);
	TEST_EQ(0, cnts[MemCnt_t::Action_t::eFailOpIdx]);
})
