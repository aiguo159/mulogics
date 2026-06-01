/**
@file arr_cntrs.hpp

@ingroup mulBase

An array of counters.

*/

#ifndef MUL_BASE_ARR_CNTRS_HPP_
#define MUL_BASE_ARR_CNTRS_HPP_

#include <algorithm>
#include <array>
#include <atomic>
#include <concepts>
#include <functional>
#include <utility>

#include "mul/base/arr_utils.hpp"
#include "mul/base/defs.hpp"

namespace mul {

template <typename AtomicOrVal_t>
struct ArrCntrAtomic {
	using type = std::conditional_t<
			requires { typename AtomicOrVal_t::value_type; },
			AtomicOrVal_t,
			std::atomic<AtomicOrVal_t>>;
};

/// An array of counters.
/// @tparam AtomicOrVal_t: atomic-like counter type (e.g. std::atomic<T>,
/// 	NonAtomic<T>) or a raw value type T (will be wrapped as std::atomic<T>).
/// @tparam cnt: number of counters.
/// @tparam NameType_t: type of the names for each counter; e.g., const char*,
/// 	const std::string.
/// @tparam p2CntNames: pointer to an array of counter names (type NameType_t);
/// 	the array must at least has cnt number of elements.
/// @tparam Idx_t: type to use as index to access individual counters, will be
/// 	converted to unsigned int for array access; can be weak-typed (unsigned)
/// 	int, or strong-typed enum or enum class (strongest).
/// @tparam RangeChkr: range-checker; NoopRangeChk can be used if a strong-typed
/// 	Idx_t is used and which is guaranteed to be converted to unsigned int
/// 	in the range of [0, cnt-1].
template <typename AtomicOrVal_t, unsigned int cntNum,
		typename NameType_t, const NameType_t * const p2CntNames,
		class Idx_t = unsigned int,
		class RangeChkr = NoopRangeChk<Idx_t, cntNum>>
	requires (cntNum >= 1) && ArrIdxRangeChkr_c<RangeChkr, Idx_t>
class ArrCntrs : public RangeChkr {

	NO_COPY_ASSIGN_MV_T(
			ArrCntrs, AtomicOrVal_t, cntNum, NameType_t, p2CntNames, Idx_t,
			RangeChkr);

	using atomic_type = typename ArrCntrAtomic<AtomicOrVal_t>::type;

	atomic_type cntrs_[cntNum]{};

public:

	using value_type = typename atomic_type::value_type;

	using RangeChkr::RangeChkr;

	inline constexpr unsigned int size() const {
		return cntNum;
	}

	inline void inc(Idx_t idx) {
		if (RangeChkr::in_range(idx)) {
			++cntrs_[static_cast<unsigned int>(idx)];
		}
	}

	inline void dec(Idx_t idx) {
		if (RangeChkr::in_range(idx)) {
			--cntrs_[static_cast<unsigned int>(idx)];
		}
	}

	inline void add(Idx_t idx, value_type v) {
		if (RangeChkr::in_range(idx)) {
			cntrs_[static_cast<unsigned int>(idx)] += v;
		}
	}

	inline void sub(Idx_t idx, value_type v) {
		if (RangeChkr::in_range(idx)) {
			cntrs_[static_cast<unsigned int>(idx)] -= v;
		}
	}

	template<typename Type>
	inline void set(Idx_t idx, Type v) {
		if (RangeChkr::in_range(idx)) {
			cntrs_[static_cast<unsigned int>(idx)] = static_cast<value_type>(v);
		}
	}

	inline void clr() noexcept {
		for (unsigned int i = 0; i < cntNum; ++i) {
			cntrs_[i] = 0;
		}
	}

	/// Return all counter values as a fixed-size array.
	/// This is thread-safe per element, but not an atomic snapshot of all
	/// counters.
	std::array<value_type, cntNum> cnt() const noexcept {
		std::array<value_type, cntNum> ar;
		vals(ar);
		return ar;
	}

	inline value_type val(Idx_t idx) const noexcept {
		if (RangeChkr::in_range(idx)) {
			return cntrs_[static_cast<unsigned int>(idx)].load();
		} else {
			return 0;
		}
	}

	inline value_type cnt_at(Idx_t idx) const noexcept {
		return val(idx);
	}

	// No range check.
	inline const atomic_type &operator[](Idx_t idx) const {
		return cntrs_[static_cast<unsigned int>(idx)];
	}

	// No range check.
	inline atomic_type &operator[](Idx_t idx) {
		return cntrs_[static_cast<unsigned int>(idx)];
	}

	/// Get counter values; the number of values returned is the smaller
	/// of the size of ar or cntNum.
	/// @tparam Arr_t: array type; must provide a size() method to get
	/// 	the size of array, and [] operator to store values into it.
	/// @param ar: array to store counter values.
	/// @return the number of counter values stored in ar.
	template <typename Arr_t> requires ArrLikeRng_c<Arr_t>
			&& requires(Arr_t &arr, value_type v) {
				arr[0] = v;
			}
	unsigned int vals(Arr_t &ar) const noexcept {
		unsigned int sz = std::min(
				static_cast<unsigned int>(ar.size()), cntNum);
		for (unsigned int i = 0; i < sz; ++i) {
			ar[i] = cntrs_[i].load();
		}
		return sz;
	}

	/// Outputs counter values using a caller-provided output function.
	///
	/// The given function is invoked as:
	/// `fn(os, valsRange, p2CntNames, args...)`, where `valsRange` is an
	/// `std::array<value_type, cnt>` filled from current counters.
	///
	/// Expected callable shape:
	/// @code
	/// OutStream& fn(OutStream&, const Rng_t&, const NameType_t*, Args...)
	/// @endcode
	///
	/// Examples using direct function adapters from `range2os.hpp`:
	/// @code
	/// cnts.output(os, mul::sio::rng2json_fn);
	///
	/// cnts.output(os, mul::sio::rng2json_fn, "  ", "    ");
	///
	/// cnts.output(os, mul::sio::rng_kv_separated_fn);
	/// cnts.output(os, mul::sio::rng_kv_separated_fn, ": ", ", ");
	/// @endcode
	template <class OutStream, class OutFn_t, class ... Args>
	OutStream &output(OutStream &os, OutFn_t &&fn, Args&&... args) const {
		std::array<value_type, cntNum> ar;
		vals(ar);
		return std::invoke(std::forward<OutFn_t>(fn), os, ar, p2CntNames,
				std::forward<Args>(args)...);
	}
};

/// A no-op counter array type with the same public surface as ArrCntrs.
///
/// All mutating APIs are ignored and read APIs return zero values.
/// `operator[]` returns a shared dummy atomic-like object to preserve
/// substitutability for code that accesses atomic methods directly.
template <typename AtomicOrVal_t, unsigned int cntNum,
		typename NameType_t, const NameType_t * const p2CntNames,
		class Idx_t = unsigned int,
		class RangeChkr = NoopRangeChk<Idx_t, cntNum>>
	requires (cntNum >= 1) && ArrIdxRangeChkr_c<RangeChkr, Idx_t>
class DummyArrCntrs : public RangeChkr {
	using atomic_type = typename ArrCntrAtomic<AtomicOrVal_t>::type;

public:

	using value_type = typename atomic_type::value_type;

	using RangeChkr::RangeChkr;

	inline constexpr unsigned int size() const {
		return cntNum;
	}

	inline void inc(Idx_t idx) {}

	inline void dec(Idx_t idx) {}

	inline void add(Idx_t idx, value_type v) {}

	inline void sub(Idx_t idx, value_type v) {}

	template<typename Type>
	inline void set(Idx_t idx, Type v) {}

	inline void clr() noexcept {}

	inline value_type val(Idx_t idx) const noexcept {
		return 0;
	}

	/// Returns a shared dummy counter reference to preserve API shape.
	inline const atomic_type &operator[](Idx_t idx) const {
		return dummy_atomic_();
	}

	/// Returns a shared dummy counter reference to preserve API shape.
	inline atomic_type &operator[](Idx_t idx) {
		return dummy_atomic_();
	}

	template <typename Arr_t> requires ArrLikeRng_c<Arr_t>
			&& requires(Arr_t &arr, value_type v) { arr[0] = v; }
	unsigned int vals(Arr_t &ar) const noexcept {
		unsigned int sz = std::min(
				static_cast<unsigned int>(ar.size()), cntNum);
		for (unsigned int i = 0; i < sz; ++i) { ar[i] = 0; }
		return sz;
	}

	template <class OutStream, class OutFn_t, class ... Args>
	OutStream &output(OutStream &os, OutFn_t &&fn, Args&&... args) const {
		std::array<value_type, cntNum> ar{};
		return std::invoke(std::forward<OutFn_t>(fn), os, ar, p2CntNames,
				std::forward<Args>(args)...);
	}

private:
	static atomic_type &dummy_atomic_() {
		static atomic_type dummy{};
		return dummy;
	}
};

}  // namespace mul

#endif  // MUL_BASE_ARR_CNTRS_HPP_
