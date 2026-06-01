/**
@file  tag_ts.hpp

Time-stamp log-tag generators for C++ logging.

@ingroup mulLog

*/

#ifndef MUL_BASE_LOG_TAG_TS_HPP_
#define MUL_BASE_LOG_TAG_TS_HPP_

#include <iomanip>
#include <string_view>

#include <sys/time.h>

#include "mul/base/log.hpp"

namespace mul {
namespace logtag {

namespace tsfmt {
	/// Date & time, locale dependent; e.g., "10/22/16:22:58:18".
	constexpr const char *DTIME = "%x:%X";
	/// Time only, locale dependent; e.g., "22:58:18".
	constexpr const char *TIME = "%X";
	/// Date & time, e.g., "161022:22:58:18"
	constexpr const char *YMD_HMS = "%y%m%d:%H:%M:%S";
	/// Time only; e.g., "22:58:18".
	constexpr const char *HMS = "%H:%M:%S";
}

/// Formatted time-stamp tag.
class FmtTs {
	const char *fmt_;
public:
	explicit FmtTs(const char *fmt) noexcept : fmt_(fmt) {}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		std::time_t t = std::time(nullptr);
		std::tm tm;
		localtime_r(&t, &tm);
		os << std::put_time(&tm, fmt_);
		return os;
	}
};

/// Formatted time-stamp followed by another tag.
/// This can also be achieved by using DualTag<>.
template <log::Tagger_c T2_t, typename Sep_t = char, const Sep_t sep = ':'>
class FmtTs2 : public FmtTs {
	T2_t g2_;

public:
	template<class ... Types>
	FmtTs2(const char *fmt, Types&& ... args)
		: FmtTs(fmt), g2_(std::forward<Types>(args)...)
	{}

	std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		FmtTs::output_tag(os, pLogMod, attr) << sep;
		g2_.output_tag(os, pLogMod, attr);
		return os;
	}
};

/// Time-stamp of epoch time: seconds.micro_seconds.
template <char sep = '.'>
struct EpochTs {
	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		struct timeval tv;
		gettimeofday(&tv, NULL);
		os << tv.tv_sec << sep << tv.tv_usec;
		return os;
	}
};

/// Time-stamp of epoch time followed by another tag.
template <log::Tagger_c T2_t,
		char sep = '.', typename Sep_t = char, const Sep_t sep2 = ':'>
class EpochTs2 {
	T2_t g2_;

public:
	template<class ... Types>
	EpochTs2(Types&& ... args) : g2_(std::forward<Types>(args)...)
	{}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		struct timeval tv;
		gettimeofday(&tv, NULL);
		os << tv.tv_sec << sep << tv.tv_usec << sep2;
		g2_.output_tag(os, pLogMod, attr);
		return os;
	}
};

}  // namespace logtag
}  // namespace mul


#endif  // MUL_BASE_LOG_TAG_TS_HPP_
