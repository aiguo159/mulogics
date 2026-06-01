/**
@file countable.hpp

Object instance counters.

@ingroup mulBase

*/

#ifndef MUL_BASE_OBJ_COUNTABLE_HPP_
#define MUL_BASE_OBJ_COUNTABLE_HPP_

#include <atomic>
#include <concepts>
#include <cstdint>

#include "mul/base/defs.hpp"

namespace mul {

/// Base class to create a class of which the number of instances are tracked.
///
/// @tparam InstCls: specialization; to count all instances under this class.
/// @tparam CntrType: underlying type of the counter, default to uint64_t.
///
/// Usage:
/// ```
/// class Derived : public ClsCountable<Derived> {};
/// Derived::Counter_t instCnt = Derived::inst_cnt();
/// template<clas T>
/// class WithTmp<T> : public ClsCountable<WithTmp<T>> {};
/// auto instCnt2 = WithTmp<T>::inst_cnt();
/// ```
template<class InstCls, std::integral CntrType=uint64_t>
class ClsCountable {
	inline static std::atomic<CntrType> nTotInstCnt_{0};
public:
	using Counter_t = CntrType;
	/// Return the number of instances counted under class InstCls.
	inline static Counter_t inst_cnt() noexcept {
		return nTotInstCnt_;
	}

protected:
	ClsCountable() noexcept { ++nTotInstCnt_; }

	~ClsCountable() noexcept { --nTotInstCnt_; }
};

/// Base class to create a class of which the number of instances are tracked
/// under a given group.
/// @tparam GroupName: specialization; to count all instances under this group.
/// @see ClsCountable
template<StrLiteral GroupName, std::integral CntrType=uint64_t>
class NamedCountable {
	inline static std::atomic<CntrType> nTotInstCnt_{0};
public:
	using Counter_t = CntrType;

	/// Return the number of instances counted under GroupName.
	inline static Counter_t inst_cnt() noexcept {
		return nTotInstCnt_;
	}

protected:
	NamedCountable() noexcept { ++nTotInstCnt_; }

	~NamedCountable() noexcept { --nTotInstCnt_; }
};

}  // namespace mul

#endif  // MUL_BASE_OBJ_COUNTABLE_HPP_
