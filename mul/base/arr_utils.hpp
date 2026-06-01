/**
@file arr_utils.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE_ARR_UTILS_HPP_
#define MUL_BASE_ARR_UTILS_HPP_

#include "mul/base/defs.hpp"


namespace mul {

// Range check: return true if the given index is within range, false otherwise.

/// Range check upper bound with compile-time constant upper bound.
/// Note: index is converted to unsigned int for comparison, so negative values
/// will be treated as large positive values and thus out of range.
template <typename Idx_t, unsigned int cnt>
struct UpperRangeChk {
	/// Returns true when idx < cnt.
	inline bool in_range(Idx_t idx) const {
		return uint_(idx) < cnt;
	}
};

/// Range check upper bound with runtime dynamic upper bound.
/// Note: index is converted to unsigned int for comparison, so negative values
/// will be treated as large positive values and thus out of range.
/// Usage example:
/// @code
/// mul::UpperRangeChkRt<int> chk{n};
/// if (chk.in_range(i)) { /* i < n */ }
/// @endcode
template <typename Idx_t>
class UpperRangeChkRt {
	unsigned int upper_;

public:
	explicit constexpr UpperRangeChkRt(unsigned int upper)
			: upper_{upper}
	{}

	/// Returns true when idx < upper_.
	inline bool in_range(Idx_t idx) const {
		return uint_(idx) < upper_;
	}
};

/// Range check [0, cnt) with compile-time constant upper bound.
/// Note: index is converted to int for comparison.
template <typename Idx_t, int cnt>
struct FullRangeChk {
	/// Returns true when idx is in [0, cnt).
	inline bool in_range(Idx_t idx) const {
		return (int_(idx) >= 0) && (int_(idx) < cnt);
	}
};

/// Range check [0, upper_) with runtime dynamic upper bound.
/// Note: index is converted to int for comparison.
/// Usage example:
/// @code
/// mul::FullRangeChkRt<int> chk{n};
/// if (chk.in_range(i)) { /* i in [0, n) */ }
/// @endcode
template <typename Idx_t>
class FullRangeChkRt {
	int upper_;

public:
	explicit constexpr FullRangeChkRt(int upper)
			: upper_{upper}
	{}

	/// Returns true when idx is in [0, upper_).
	inline bool in_range(Idx_t idx) const {
		return (int_(idx) >= 0) && (int_(idx) < upper_);
	}
};

static_assert(mul::ArrIdxRangeChkr_c<mul::UpperRangeChk<int, 4>, int>);
static_assert(mul::ArrIdxRangeChkr_c<mul::UpperRangeChkRt<int>, int>);
static_assert(mul::ArrIdxRangeChkr_c<mul::FullRangeChk<int, 4>, int>);
static_assert(mul::ArrIdxRangeChkr_c<mul::FullRangeChkRt<int>, int>);

}  // namespace mul

#endif  // MUL_BASE_ARR_UTILS_HPP_
