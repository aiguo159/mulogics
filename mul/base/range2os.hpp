/**
@file range2os.hpp

@ingroup mulBase

Range output helpers.

*/

#ifndef MUL_BASE_RANGE2OS_HPP_
#define MUL_BASE_RANGE2OS_HPP_

#include <ranges>
#include <utility>

#include "mul/base/defs.hpp"

namespace mul {
namespace sio {

/// Writes range values as a single-line JSON object.
/// Warning: does not perform JSON escaping or input validation.
/// Intended only for simple safe inputs (e.g., counter names without '"').
template <class OutStream, std::ranges::input_range Rng_t, typename NameType>
OutStream &rng2json(OutStream &os, const Rng_t &rng,
		const NameType * const p2CntNames) {
	if constexpr (ArrLikeRng_c<Rng_t>) {
		auto n = rng.size();
		if (n > 0) {
			os << '{';
			decltype(n) i = 0;
			if (n > 1) {
				for (; i < n - 1; ++i) {
					os << '"' << p2CntNames[i] << "\":" << rng[i] << ',';
				}
			}
			os << '"' << p2CntNames[i] << "\":" << rng[i] << '}';
		} else {
			os << "{}";
		}
	} else {
		auto it = std::ranges::begin(rng);
		auto end = std::ranges::end(rng);
		if (it != end) {
			os << '{';
			std::size_t i = 0;
			os << '"' << p2CntNames[i] << "\":" << *it;
			++it;
			++i;
			for (; it != end; ++it, ++i) {
				os << ",\"" << p2CntNames[i] << "\":" << *it;
			}
			os << '}';
		} else {
			os << "{}";
		}
	}
	return os;
}

/// Writes range values as an indented multi-line JSON object.
/// Warning: does not perform JSON escaping or input validation.
/// Intended only for simple safe inputs (e.g., counter names without '"').
template <class OutStream, std::ranges::input_range Rng_t, typename NameType,
		class Indent_t>
OutStream &rng2json(OutStream &os, const Rng_t &rng,
		const NameType * const p2CntNames,
		const Indent_t &firstInd, const Indent_t &subInd) {
	if constexpr (ArrLikeRng_c<Rng_t>) {
		auto n = rng.size();
		if (n > 0) {
			os << firstInd << "{\n";
			decltype(n) i = 0;
			if (n > 1) {
				for (; i < n - 1; ++i) {
					os << subInd << '"' << p2CntNames[i] << "\":" << rng[i]
							<< ",\n";
				}
			}
			os << subInd << '"' << p2CntNames[i] << "\":" << rng[i] << "\n"
					<< firstInd << "}\n";
		} else {
			os << firstInd << "{}\n";
		}
	} else {
		auto it = std::ranges::begin(rng);
		auto end = std::ranges::end(rng);
		if (it != end) {
			os << firstInd << "{\n";
			std::size_t i = 0;
			os << subInd << '"' << p2CntNames[i] << "\":" << *it;
			++it;
			++i;
			for (; it != end; ++it, ++i) {
				os << ",\n" << subInd << '"' << p2CntNames[i] << "\":" << *it;
			}
			os << "\n" << firstInd << "}\n";
		} else {
			os << firstInd << "{}\n";
		}
	}
	return os;
}

/// Writes range values as a comma-separated list.
/// Warning: does not perform CSV escaping or input validation.
/// Intended only for simple safe inputs (e.g., names/values without ',').
template <class OutStream, std::ranges::input_range Rng_t>
OutStream &rng2csv(OutStream &os, const Rng_t &rng) {
	if constexpr (ArrLikeRng_c<Rng_t>) {
		auto n = rng.size();
		if (n > 0) {
			decltype(n) i = 0;
			if (n > 1) {
				for (; i < n - 1; ++i) {
					os << rng[i] << ',';
				}
			}
			os << rng[i];
		}
	} else {
		auto it = std::ranges::begin(rng);
		auto end = std::ranges::end(rng);
		if (it != end) {
			os << *it;
			++it;
			for (; it != end; ++it) {
				os << ',' << *it;
			}
		}
	}
	return os;
}

/// Writes key-value pairs in one line with configurable connector and separator.
template <class OutStream, std::ranges::input_range Rng_t, typename NameType,
		typename ConnType=const char*, typename SepType=const char*>
OutStream &rng_kv_separated(OutStream &os, const Rng_t &rng,
		const NameType * const p2CntNames, const ConnType contr=": ",
		const SepType sep=", ") {
	if constexpr (ArrLikeRng_c<Rng_t>) {
		auto n = rng.size();
		if (n > 0) {
			decltype(n) i = 0;
			if (n > 1) {
				for (; i < n - 1; ++i) {
					os << p2CntNames[i] << contr << rng[i] << sep;
				}
			}
			os << p2CntNames[i] << contr << rng[i];
		}
	} else {
		auto it = std::ranges::begin(rng);
		auto end = std::ranges::end(rng);
		if (it != end) {
			std::size_t i = 0;
			os << p2CntNames[i] << contr << *it;
			++it;
			++i;
			for (; it != end; ++it, ++i) {
				os << sep << p2CntNames[i] << contr << *it;
			}
		}
	}
	return os;
}

/// Writes key-value pairs as one pair per line.
template <class OutStream, std::ranges::input_range Rng_t, typename NameType,
		typename ConnType=char>
OutStream &rng_kv_lines(OutStream &os, const Rng_t &rng,
		const NameType * const p2CntNames, const ConnType contr=':') {
	if constexpr (ArrLikeRng_c<Rng_t>) {
		auto n = rng.size();
		if (n > 0) {
			for (decltype(n) i = 0; i < n; ++i) {
				os << p2CntNames[i] << contr << rng[i] << "\n";
			}
		}
	} else {
		std::size_t i = 0;
		for (auto it = std::ranges::begin(rng); it != std::ranges::end(rng);
				++it, ++i) {
			os << p2CntNames[i] << contr << *it << "\n";
		}
	}
	return os;
}

/// Writes key-value pairs as one pair per line with leading indentation.
template <class OutStream, std::ranges::input_range Rng_t, typename NameType,
		class Indent_t, typename ConnType=char>
OutStream &rng_kv_lines2(OutStream &os, const Rng_t &rng,
		const NameType * const p2CntNames, const Indent_t &ind,
		const ConnType contr=':') {
	if constexpr (ArrLikeRng_c<Rng_t>) {
		auto n = rng.size();
		if (n > 0) {
			for (decltype(n) i = 0; i < n; ++i) {
				os << ind << p2CntNames[i] << contr << rng[i] << "\n";
			}
		}
	} else {
		std::size_t i = 0;
		for (auto it = std::ranges::begin(rng); it != std::ranges::end(rng);
				++it, ++i) {
			os << ind << p2CntNames[i] << contr << *it << "\n";
		}
	}
	return os;
}

/// Writes only non-zero range values as a single-line JSON object.
/// Warning: does not perform JSON escaping or input validation.
/// Intended only for simple safe inputs (e.g., counter names without '"').
template <class OutStream, std::ranges::input_range Rng_t, typename NameType>
OutStream &rng2json_no0(OutStream &os, const Rng_t &rng,
		const NameType * const p2CntNames) {
	if constexpr (ArrLikeRng_c<Rng_t>) {
		auto n = rng.size();
		if (n > 0) {
			os << '{';
			bool hasOut = false;
			for (decltype(n) i = 0; i < n; ++i) {
				if (rng[i] != 0) {
					if (hasOut) { os << ','; }
					os << '"' << p2CntNames[i] << "\":" << rng[i];
					hasOut = true;
				}
			}
			os << '}';
		} else {
			os << "{}";
		}
	} else {
		os << '{';
		bool hasOut = false;
		std::size_t i = 0;
		for (auto it = std::ranges::begin(rng); it != std::ranges::end(rng);
				++it, ++i) {
			if (*it != 0) {
				if (hasOut) { os << ','; }
				os << '"' << p2CntNames[i] << "\":" << *it;
				hasOut = true;
			}
		}
		os << '}';
	}
	return os;
}

/// Writes only non-zero range values as an indented multi-line JSON object.
/// Warning: does not perform JSON escaping or input validation.
/// Intended only for simple safe inputs (e.g., counter names without '"').
template <class OutStream, std::ranges::input_range Rng_t, typename NameType,
		class Indent_t>
OutStream &rng2json_no0(OutStream &os, const Rng_t &rng,
		const NameType * const p2CntNames,
		const Indent_t &firstInd, const Indent_t &subInd) {
	if constexpr (ArrLikeRng_c<Rng_t>) {
		auto n = rng.size();
		if (n > 0) {
			os << firstInd << "{\n";
			bool hasOut = false;
			for (decltype(n) i = 0; i < n; ++i) {
				if (rng[i] != 0) {
					if (hasOut) { os << ",\n"; }
					os << subInd << '"' << p2CntNames[i] << "\":" << rng[i];
					hasOut = true;
				}
			}
			if (hasOut) { os << "\n"; }
			os << firstInd << "}\n";
		} else {
			os << firstInd << "{}\n";
		}
	} else {
		auto it = std::ranges::begin(rng);
		auto end = std::ranges::end(rng);
		if (it != end) {
			os << firstInd << "{\n";
			bool hasOut = false;
			std::size_t i = 0;
			for (; it != end; ++it, ++i) {
				if (*it != 0) {
					if (hasOut) { os << ",\n"; }
					os << subInd << '"' << p2CntNames[i] << "\":" << *it;
					hasOut = true;
				}
			}
			if (hasOut) { os << "\n"; }
			os << firstInd << "}\n";
		} else {
			os << firstInd << "{}\n";
		}
	}
	return os;
}

/// Callable adapter for rng2json overloads.
///
/// Usage:
/// @code
/// std::array<int, 2> vals{7, 9};
/// const char *names[] = {"x", "y"};
/// mul::sio::rng2json_fn(std::cout, vals, names);
/// mul::sio::rng2json_fn(std::cout, vals, names, "  ", "    ");
///
/// // With ArrCntrs::output:
/// // cnts.output(std::cout, mul::sio::rng2json_fn);
/// // cnts.output(std::cout, mul::sio::rng2json_fn, "  ", "    ");
/// @endcode
struct Rng2JsonFn {
	template <class OutStream, std::ranges::input_range Rng_t,
			typename NameType>
	OutStream &operator()(OutStream &os, const Rng_t &rng,
			const NameType * const p2CntNames) const {
		return rng2json(os, rng, p2CntNames);
	}

	template <class OutStream, std::ranges::input_range Rng_t,
			typename NameType, class Indent_t>
	OutStream &operator()(OutStream &os, const Rng_t &rng,
			const NameType * const p2CntNames,
			const Indent_t &firstInd, const Indent_t &subInd) const {
		return rng2json(os, rng, p2CntNames, firstInd, subInd);
	}

	template <class OutStream, std::ranges::input_range Rng_t,
			typename NameType>
	OutStream &operator()(OutStream &os, const Rng_t &rng,
			const NameType * const p2CntNames,
			const char *firstInd, const char *subInd) const {
		return rng2json(os, rng, p2CntNames, firstInd, subInd);
	}
};

/// Callable adapter for rng_kv_separated overloads.
///
/// Usage:
/// @code
/// std::array<int, 2> vals{7, 9};
/// const char *names[] = {"x", "y"};
/// mul::sio::rng_kv_separated_fn(std::cout, vals, names);
/// mul::sio::rng_kv_separated_fn(std::cout, vals, names, ": ", ", ");
///
/// // With ArrCntrs::output:
/// // cnts.output(std::cout, mul::sio::rng_kv_separated_fn);
/// @endcode
struct RngKvSeparatedFn {
	template <class OutStream, std::ranges::input_range Rng_t,
			typename NameType>
	OutStream &operator()(OutStream &os, const Rng_t &rng,
			const NameType * const p2CntNames) const {
		return rng_kv_separated(os, rng, p2CntNames);
	}

	template <class OutStream, std::ranges::input_range Rng_t,
			typename NameType, typename ConnType, typename SepType>
	OutStream &operator()(OutStream &os, const Rng_t &rng,
			const NameType * const p2CntNames,
			const ConnType &contr, const SepType &sep) const {
		return rng_kv_separated(os, rng, p2CntNames, contr, sep);
	}
};

inline constexpr Rng2JsonFn rng2json_fn{};
inline constexpr RngKvSeparatedFn rng_kv_separated_fn{};

}  // namespace sio
}  // namespace mul

#endif  // MUL_BASE_RANGE2OS_HPP_
