/**
@file stopwatch.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE_STOPWATCH_HPP_
#define MUL_BASE_STOPWATCH_HPP_

#include <cstdint>
#include <chrono>
#include <iostream>
#include <string_view>

namespace mul {

/// A simple stopwatch class for measuring elapsed time.
/// @tparam Clock_t The clock type to use for measuring time.
///   Defaults to std::chrono::steady_clock.
template<typename Clock_t = std::chrono::steady_clock>
class Stopwatch {
	typename Clock_t::time_point tpStart_;
	typename Clock_t::time_point tpEnd_;
public:
	Stopwatch() : tpStart_(std::chrono::steady_clock::now()), tpEnd_(tpStart_)
	{}

	inline void stop() {
		tpEnd_ = std::chrono::steady_clock::now();
	}

	/// Gets duration from start to stop;
	/// Duration is something like std::chrono::nanoseconds.
	template<class Duration = std::chrono::nanoseconds>
	inline uint64_t get_duration() {
		return std::chrono::duration_cast<Duration>(tpEnd_ - tpStart_).count();
	}
};

/// @brief A stopwatch class that prints the elapsed time upon destruction.
/// @tparam Duration The duration type to use for printing.
///   Defaults to std::chrono::nanoseconds.
/// @tparam Clock_t The clock type to use for measuring time.
///   Defaults to std::chrono::steady_clock.
template<typename Duration = std::chrono::nanoseconds,
		typename Clock_t = std::chrono::steady_clock>
class StopwatchPrint: public Stopwatch<Clock_t> {
	std::ostream &os_;
	const std::string tag_;
public:
	/// outStrm is not owned; make sure it is valid during the lifetime of
	/// this object.
	/// @param outStrm
	/// @param tag
	StopwatchPrint(std::ostream &outStrm, const std::string &tag) noexcept
		: os_(outStrm), tag_(tag)
	{}

	~StopwatchPrint() {
		this->stop();
		os_ << tag_ << ": " << this->template get_duration<Duration>() << "\n";
	}
};

using StopwatchPrintNs = StopwatchPrint<std::chrono::nanoseconds>;
using StopwatchPrintUs = StopwatchPrint<std::chrono::microseconds>;
using StopwatchPrintMs = StopwatchPrint<std::chrono::milliseconds>;

}  // namespace mul

#endif  // MUL_BASE_STOPWATCH_HPP_
