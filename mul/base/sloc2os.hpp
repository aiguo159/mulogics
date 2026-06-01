/**
@file sloc2os.hpp

@ingroup mulBase

Source location output formatters for ostream.

*/

#ifndef MUL_BASE_SLOC2OS_HPP_
#define MUL_BASE_SLOC2OS_HPP_

#include <source_location>

#include "mul/base/defs.hpp"

namespace mul {

/// Output source-location in the format of "file#line".
template<typename T = char, T sep = '#'>
struct SlocFileLine {
	const std::source_location &loc_;

	explicit SlocFileLine(const std::source_location &loc ARG_BORROW) noexcept
		: loc_{loc}
	{}

	template<class Ostream_t>
	inline Ostream_t &out2os(Ostream_t &os) const
	{
		os << loc_.file_name() << sep << loc_.line();
		return os;
	}
};

/// Output source-location in the format of "function@file".
template<typename T = char, const T sep = '@'>
struct SlocFuncFile {
	const std::source_location &loc_;

	explicit SlocFuncFile(const std::source_location &loc ARG_BORROW) noexcept
		: loc_{loc}
	{}

	template<class Ostream_t>
	inline Ostream_t &out2os(Ostream_t &os) const
	{
		os << loc_.function_name() << sep << loc_.file_name();
		return os;
	}
};


/// Output source-location in the format of "function@file#line".
template<typename T = char, const T sep1 = '@', const T sep2 = '#'>
struct SlocFuncFileLine {
	const std::source_location &loc_;

	explicit SlocFuncFileLine(const std::source_location &loc ARG_BORROW)
			noexcept : loc_{loc}
	{}

	template<class Ostream_t>
	inline Ostream_t &out2os(Ostream_t &os) const
	{
		os << loc_.function_name() << sep1 << loc_.file_name()
				<< sep2 << loc_.line();
		return os;
	}
};

/// Output source-location in the format of "file#line:column".
template<typename T = char, const T sep1 = '#', const T sep2 = ':'>
struct SlocFileLineCol {
	const std::source_location &loc_;

	explicit SlocFileLineCol(const std::source_location &loc ARG_BORROW)
			noexcept : loc_{loc}
	{}

	template<class Ostream_t>
	inline Ostream_t &out2os(Ostream_t &os) const
	{
		os << loc_.file_name() << sep1 << loc_.line() << sep2 << loc_.column();
		return os;
	}
};

}  // namespace mul

#endif  // MUL_BASE_SLOC2OS_HPP_
