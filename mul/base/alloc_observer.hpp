/**
@file alloc_observer.hpp

@ingroup mulBase

Observer to use with std::allocator do memory/operation accounting etc.
*/

#ifndef MUL_BASE_ALLOC_OBSERVER_HPP_
#define MUL_BASE_ALLOC_OBSERVER_HPP_

#include <array>
#include <atomic>
#include <memory>

#include "mul/base/arr_cntrs.hpp"
#include "mul/base/defs.hpp"

namespace mul {

namespace mm {

/// @brief Count allocated blocks.
/// @tparam Backend_t Counter backend type, e.g., std::atomic_int64_t.
template<typename Backend_t = std::atomic_int64_t>
struct CountBlocks {

	using Cntr_t = Backend_t;

	using Value_t = typename Cntr_t::value_type;

	inline static void on_allocated(
			Cntr_t *pCntr, std::size_t n, std::size_t /* sz */) {
		pCntr->fetch_add(n, std::memory_order_relaxed);
	}

	inline static void on_deallocate(
			Cntr_t *pCntr, std::size_t n, std::size_t /* sz */) {
		pCntr->fetch_sub(n, std::memory_order_relaxed);
	}

	inline static void on_alloc_fail(
			Cntr_t * /* pCntr */, std::size_t /* n */, std::size_t /* sz */)
	{}

	inline static Value_t cnt(const Cntr_t *pCntr) {
		return pCntr->load(std::memory_order_relaxed);
	}

	inline static void clr(Cntr_t *pCntr) {
		pCntr->store(0, std::memory_order_relaxed);
	}
};

/// @brief Count allocated bytes.
/// @tparam Backend_t Counter backend type, e.g., std::atomic_int64_t.
template<typename Backend_t = std::atomic_int64_t>
struct CountBytes {

	using Cntr_t = Backend_t;

	using Value_t = typename Cntr_t::value_type;

	inline static void on_allocated(
			Cntr_t *pCntr, std::size_t n, std::size_t sz) {
		pCntr->fetch_add(sz * n, std::memory_order_relaxed);
	}

	inline static void on_deallocate(
			Cntr_t *pCntr, std::size_t n, std::size_t sz) {
		pCntr->fetch_sub(sz * n, std::memory_order_relaxed);
	}

	inline static void on_alloc_fail(
			Cntr_t * /* pCntr */, std::size_t /* n */, std::size_t /* sz */)
	{}

	inline static Value_t cnt(const Cntr_t *pCntr) {
		return pCntr->load(std::memory_order_relaxed);
	}

	inline static void clr(Cntr_t *pCntr) {
		pCntr->store(0, std::memory_order_relaxed);
	}
};

/// @brief Count allocated blocks and bytes.
/// @tparam Backend_t Counter backend type, e.g., std::atomic_int64_t.
template<typename Backend_t = std::atomic_int64_t>
struct CountBlksBytes {
	enum CntIdx {
		eBlkCntIdx = 0,
		eByteCntIdx = 1,
		// Total # of indices.
		eNumOfIdx = 2
	};

	static constexpr const char *CntNames[] = {
			"BlockCnt", "ByteCnt", "OutOfRange"
	};

	using Cntr_t = ArrCntrs<Backend_t, eNumOfIdx, const char*, CntNames,
			CntIdx>;
	using Value_t = std::array<typename Cntr_t::value_type, eNumOfIdx>;
	using EachVal_t = typename Cntr_t::value_type;

	inline static void on_allocated(
			Cntr_t *pCntr, std::size_t n, std::size_t sz) {
		pCntr->add(eBlkCntIdx, n);
		pCntr->add(eByteCntIdx, sz * n);
	}

	inline static void on_deallocate(
			Cntr_t *pCntr, std::size_t n, std::size_t sz) {
		pCntr->sub(eBlkCntIdx, n);
		pCntr->sub(eByteCntIdx, sz * n);
	}

	inline static void on_alloc_fail(
			Cntr_t * /* pCntr */, std::size_t /* n */, std::size_t /* sz */)
	{}

	inline static Value_t cnt(const Cntr_t *pCntr) {
		return pCntr->cnt();
	}

	inline static void clr(Cntr_t *pCntr) {
		pCntr->clr();
	}
};

/// @brief Count allocated blocks, bytes, and operations.
/// @tparam Backend_t Counter backend type, e.g., std::atomic_int64_t.
template<typename Backend_t = std::atomic_int64_t>
struct CountBlksBytesOps {
	enum CntIdx {
		eBlkCntIdx = 0,
		eByteCntIdx = 1,
		eAllocOpIdx,
		eFreeOpIdx,
		eFailOpIdx,
		// Total # of indices.
		eNumOfIdx
	};

	static constexpr const char *CntNames[] = {
			"BlockCnt", "ByteCnt", "AllocOpCnt", "FreeOpCnt",
			"AllocFailCnt", "OutOfRange"
	};

	using Cntr_t = ArrCntrs<Backend_t, eNumOfIdx, const char*, CntNames,
			CntIdx>;
	using Value_t = std::array<typename Cntr_t::value_type, eNumOfIdx>;
	using EachVal_t = typename Cntr_t::value_type;

	inline static void on_allocated(
			Cntr_t *pCntr, std::size_t n, std::size_t sz) {
		pCntr->add(eBlkCntIdx, n);
		pCntr->add(eByteCntIdx, sz * n);
		pCntr->add(eAllocOpIdx, 1);
	}

	inline static void on_deallocate(
			Cntr_t *pCntr, std::size_t n, std::size_t sz) {
		pCntr->sub(eBlkCntIdx, n);
		pCntr->sub(eByteCntIdx, sz * n);
		pCntr->add(eFreeOpIdx, 1);
	}

	inline static void on_alloc_fail(
			Cntr_t *pCntr, std::size_t /* n */, std::size_t /* sz */)
	{
		pCntr->add(eFailOpIdx, 1);
	}

	inline static Value_t cnt(const Cntr_t *pCntr) {
		return pCntr->cnt();
	}

	inline static void clr(Cntr_t *pCntr) {
		pCntr->clr();
	}
};
}  // namespace mm

/// @brief Counting allocator observer that uses a CntAction_t to perform
///   counting actions on memory allocation events.
/// @tparam CntAction_t Counter action type, e.g., mm::CountBlocks.
template<typename CntAction_t>
class CountingAllocObserver {
	inline static typename CntAction_t::Cntr_t g_defaultCntr_{};

	typename CntAction_t::Cntr_t *pCntr_;

public:

	using Action_t = CntAction_t;
	using Cntr_t   = typename CntAction_t::Cntr_t;
	using Value_t  = typename CntAction_t::Value_t;

	explicit CountingAllocObserver() : pCntr_(&g_defaultCntr_)
	{}

	explicit CountingAllocObserver(typename CntAction_t::Cntr_t *cntr)
		: pCntr_(cntr)
	{}

	CountingAllocObserver(const CountingAllocObserver<CntAction_t> &sc)
		: pCntr_(sc.pCntr_)
	{}

	inline void on_allocated(std::size_t n, std::size_t sz) {
		CntAction_t::on_allocated(pCntr_, n, sz);
	}

	inline void on_alloc_fail(std::size_t n, std::size_t sz) {
		CntAction_t::on_alloc_fail(pCntr_, n, sz);
	}

	inline void on_deallocate(std::size_t n, std::size_t sz) {
		CntAction_t::on_deallocate(pCntr_, n, sz);
	}

	inline bool operator == (
			const CountingAllocObserver<CntAction_t> &c2) const {
		return pCntr_ == c2.pCntr_;
	}

	inline typename CntAction_t::Value_t cnt() const {
		return CntAction_t::cnt(pCntr_);
	}

	inline void clr() {
		CntAction_t::clr(pCntr_);
	}

	inline static typename CntAction_t::Value_t default_cnt() {
		return CntAction_t::cnt(&g_defaultCntr_);
	}

	inline static void clr_default_cnt() {
		CntAction_t::clr(&g_defaultCntr_);
	}
};

/// Count the number of memory blocks used (allocated).
template<typename Backend_t = std::atomic_int64_t>
using BlkUseCount = CountingAllocObserver<mm::CountBlocks<Backend_t>>;

/// Count the amount of memory used (allocated).
template<typename Backend_t = std::atomic_int64_t>
using MemUseCount = CountingAllocObserver<mm::CountBytes<Backend_t>>;

/// Count the number of memory blocks and the amount of memory used (allocated).
template<typename Backend_t = std::atomic_int64_t>
using BlkMemCount = CountingAllocObserver<mm::CountBlksBytes<Backend_t>>;

/// Count the number of memory blocks and the amount of memory used (allocated),
/// and the accumulated number of memory alloc/alloc-fail/free operations.
template<typename Backend_t = std::atomic_int64_t>
using BlkMemOpsCount = CountingAllocObserver<mm::CountBlksBytesOps<Backend_t>>;


/// Creates a specialized memory allocator from an existing allocator and
/// an observer.
/// Note: Uses composition instead of inheritance for the allocator to avoid
/// C++23/libc++ issues where inheriting from std::allocator causes the base
/// class's allocate() to be called instead of the derived version.
/// @tparam T Allocator value type.
/// @tparam ObserverType Allocator observer type, which must satisfy
///   AllocObserver_c.
/// @tparam AllocatorType Allocator template type, default to std::allocator.
template<typename T, AllocObserver_c ObserverType,
	template<typename> typename AllocatorType = std::allocator>
struct ObservedAllocator : public ObserverType {

	using Allocator_t = AllocatorType<T>;
	using Observer_t  = ObserverType;
	using value_type  = T;

private:
	[[no_unique_address]] Allocator_t alloc_;

public:
	ObservedAllocator() = default;

	template<class ... Types>
	ObservedAllocator(const ObserverType &obs, Types&& ... args)
		: ObserverType{obs}, alloc_{std::forward<Types>(args)...}
	{}

	// Explicit copy constructor to ensure proper copying.
	ObservedAllocator(const ObservedAllocator &other)
		: ObserverType(static_cast<const ObserverType&>(other)),
		  alloc_(other.alloc_)
	{}

	template<class U>
	ObservedAllocator(
			const ObservedAllocator<U, ObserverType, AllocatorType> &other)
		: ObserverType(other), alloc_(other.get_allocator())
	{}

#if __cplusplus >= 202002L
	[[nodiscard]] constexpr T *allocate(std::size_t n) {
#else
	[[nodiscard]] T *allocate(std::size_t n) {
#endif
	try {
		T *p = alloc_.allocate(n);
		ObserverType::on_allocated(n, sizeof(T));
		return p;
	} catch (...) {
			ObserverType::on_alloc_fail(n, sizeof(T));
		throw;
		}
	}

#if __cplusplus >= 202002L
	constexpr void deallocate(T *p, std::size_t n) {
#else
	void deallocate(T *p, std::size_t n) {
#endif
		ObserverType::on_deallocate(n, sizeof(T));
		alloc_.deallocate(p, n);
	}

	template<class U> struct rebind {
		using other = ObservedAllocator<U, ObserverType, AllocatorType>;
	};

	// Required for proper allocator propagation in containers.
	// Without this, std::allocator_traits::select_on_container_copy_construction
	// may return a default-constructed allocator that doesn't share the counter.
	// Container assignment intentionally keeps the destination container's
	// existing observer; no assignment-propagation traits are declared here.
	ObservedAllocator select_on_container_copy_construction() const {
		return *this;
	}

	// Provide access to the underlying allocator for rebind copy constructor.
	const Allocator_t& get_allocator() const noexcept { return alloc_; }
};

template<class T1, class T2, AllocObserver_c ObserverType,
	template<typename> typename AllocatorType>
bool operator == (const ObservedAllocator<T1, ObserverType, AllocatorType> &lhs,
		const ObservedAllocator<T2, ObserverType, AllocatorType> &rhs) noexcept
{
	return (static_cast<const ObserverType&>(lhs)
				== static_cast<const ObserverType&>(rhs))
			&& (lhs.get_allocator() == rhs.get_allocator());
}

#if __cplusplus < 202002L

template<class T1, class T2, AllocObserver_c ObserverType,
	template<typename> typename AllocatorType>
bool operator != (const ObservedAllocator<T1, ObserverType, AllocatorType> &lhs,
		const ObservedAllocator<T2, ObserverType, AllocatorType> &rhs) noexcept
{
	return !(lhs == rhs);
}

#endif  // __cplusplus < 202002L

}  // namespace mul

#endif  // MUL_BASE_ALLOC_OBSERVER_HPP_
