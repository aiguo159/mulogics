/**
@file tagger.hpp

Tagger: tag generator.

A logger may prefix log messages with tags to identify where the log
is produced or to include other information.

@ingroup mulLog

*/

#ifndef MUL_BASE_LOG_TAGGER_HPP_
#define MUL_BASE_LOG_TAGGER_HPP_

#include <charconv>
#include <cstring>
#include <memory>
#include <sstream>
#include <string_view>
#include <tuple>

#include "mul/base/log.hpp"

namespace mul {
namespace logtag {

#if __cplusplus >= 202002L

//template<const char *sep = ":">

#endif

namespace _ch {
const char colon = ':';
const char hash = '#';
}  // namespace _ch

namespace _priv {

inline void put_sv(std::streambuf *rb, std::string_view s) {
	rb->sputn(s.data(), static_cast<std::streamsize>(s.size()));
}

inline void put_cstr(std::streambuf *rb, const char *s) {
	rb->sputn(s, static_cast<std::streamsize>(std::strlen(s)));
}

inline void put_int(std::streambuf *rb, int v) {
	char buf[16];
	auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), v);
	rb->sputn(buf, ptr - buf);
}

}  // namespace _priv

// A pair of values that will be printed with a separator in between.
// Internally used for logging tag.
template<typename T1, typename T2, typename Ts = char,
		const Ts sep = _ch::colon>
struct _SepPair {
	T1 first;
	T2 second;
	_SepPair(T1 v1, T2 v2) : first(v1), second(v2)
	{}
};

template<typename T1, typename T2, typename Ts, const Ts sep>
inline std::ostream& operator << (
		std::ostream &os, const _SepPair<T1, T2, Ts, sep> &t)
{
	os << t.first << sep << t.second;
	return os;
}

/// Tagger that generates tags in the format of "logModName:logLvl".
template<typename T = char, const T sep = _ch::colon>
struct NameLvl {
	typedef _SepPair<const std::string_view&, int, T, sep> Tag_t;

	inline Tag_t operator () (
			const LogModule *pLogMod, const LogAttr &attr) const {
		return Tag_t{pLogMod->name(), attr.nLvl_};
	}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr attr) const
	{
		auto *rb = os.rdbuf();
		_priv::put_sv(rb, pLogMod->name());
		rb->sputc(sep);
		_priv::put_int(rb, attr.nLvl_);
		return os;
	}
};

using NameLvl_ = NameLvl<>;

/// Tagger that generates tags in the format of "file#line".
template<typename T = char, const T sep = _ch::hash>
struct FileLine {
	typedef _SepPair<const char *, int, T, sep> Tag_t;

	inline Tag_t operator () (
			const LogModule *pLogMod, const LogAttr &attr) const {
		return Tag_t{attr.psFile_, attr.nLine_};
	}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		auto *rb = os.rdbuf();
		_priv::put_cstr(rb, attr.psFile_);
		rb->sputc(sep);
		_priv::put_int(rb, attr.nLine_);
		return os;
	}
};

using FileLine_ = FileLine<>;

// A group of values that will be printed with separators in between.
// Internally used as logging tag.
template<typename T1, const T1 sep1, typename T2, const T2 sep2>
struct _SepNvfl {
	const std::string_view &modName_;
	int lvl_;
	const char *psFile_;
	int line_;

	_SepNvfl(const std::string_view &modName, const LogAttr &attr)
		: modName_(modName), lvl_(attr.nLvl_),
		  psFile_(attr.psFile_), line_(attr.nLine_)
	{}

};

template<typename T1, const T1 sep1, typename T2, const T2 sep2>
inline std::ostream& operator << (std::ostream &os,
		const _SepNvfl<T1, sep1, T2, sep2> &t)
{
	os << t.modName_ << sep1 << t.lvl_ << sep1 << t.psFile_ << sep2 << t.line_;
	return os;
}

/// Tagger that generates tags in the format of "modName:lvl:file#line".
template<typename T1 = char, const T1 sep1 = _ch::colon,
		typename T2 = char, const T2 sep2 = _ch::hash>
struct ModLvlFileLine {

	typedef _SepNvfl<T1, sep1, T2, sep2> Tag_t;

	inline Tag_t operator () (
			const LogModule *pLogMod, const LogAttr &attr) const {
		return Tag_t{pLogMod->name(), attr};
	}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		auto *rb = os.rdbuf();
		_priv::put_sv(rb, pLogMod->name());
		rb->sputc(sep1);
		_priv::put_int(rb, attr.nLvl_);
		rb->sputc(sep1);
		_priv::put_cstr(rb, attr.psFile_);
		rb->sputc(sep2);
		_priv::put_int(rb, attr.nLine_);
		return os;
	}
};

typedef ModLvlFileLine<> ModLvlFileLine_;

// Taggers above support both output_tag() function and io-manipulator style
// output. Taggers below only support output_tag() function.

/// Tagger that generates tags in the format of "LOG:modName:logLvl".
template<typename T = char, const T sep = _ch::colon>
struct LogNameLvl {
	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		auto *rb = os.rdbuf();
		rb->sputn("LOG:", 4);
		_priv::put_sv(rb, pLogMod->name());
		rb->sputc(sep);
		_priv::put_int(rb, attr.nLvl_);
		return os;
	}
};

/// Tagger that generates tags in the format of "DBG:modName:logLvl".
template<typename T = char, const T sep = _ch::colon>
struct DbgNameLvl {
	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		auto *rb = os.rdbuf();
		rb->sputn("DBG:", 4);
		_priv::put_sv(rb, pLogMod->name());
		rb->sputc(sep);
		_priv::put_int(rb, attr.nLvl_);
		return os;
	}
};

/// Tagger that generates tags in the format of "$prefix:modName:logLvl".
template<typename T = char, const T sep = _ch::colon>
class PfxNameLvl {
	const std::string_view pfx_;
public:
	PfxNameLvl(const char *pfx) : pfx_(pfx)
	{}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		auto *rb = os.rdbuf();
		_priv::put_sv(rb, pfx_);
		_priv::put_sv(rb, pLogMod->name());
		rb->sputc(sep);
		_priv::put_int(rb, attr.nLvl_);
		return os;
	}
};

/// Tagger that generates tags in the format of "modName:logLvl:$post".
template<typename T = char, const T sep = _ch::colon>
class NameLvlPost {
	const std::string_view post_;
public:
	NameLvlPost(const char *post) : post_(post)
	{}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		auto *rb = os.rdbuf();
		_priv::put_sv(rb, pLogMod->name());
		rb->sputc(sep);
		_priv::put_int(rb, attr.nLvl_);
		_priv::put_sv(rb, post_);
		return os;
	}
};

/// Tagger that generates tags in the format of "$prefix:modName:logLvl:$post".
template<typename T = char, const T sep = _ch::colon>
class P2NameLvl {
	const std::string_view pfx_;
	const std::string_view post_;
public:
	P2NameLvl(const char *pfx, const char *post) : pfx_(pfx), post_(post)
	{}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		auto *rb = os.rdbuf();
		_priv::put_sv(rb, pfx_);
		_priv::put_sv(rb, pLogMod->name());
		rb->sputc(sep);
		_priv::put_int(rb, attr.nLvl_);
		_priv::put_sv(rb, post_);
		return os;
	}
};

/// Tagger that concatenates 2 tags generated by 2 taggers to produce tags.
template <log::Tagger_c T1_t, log::Tagger_c T2_t>
class Dual {
	T1_t t1_;
	T2_t t2_;
public:
	// Arguments tp_1 & tp_2 must be of types accepted by std::make_from_tuple
	// (e.g., std::tuple).
	template<typename Tp1_t, typename Tp2_t>
	Dual(const Tp1_t &tp_1, const Tp2_t &tp_2)
		: t1_(std::make_from_tuple<T1_t>(tp_1)),
		  t2_(std::make_from_tuple<T2_t>(tp_2))
	{}

	Dual(const T1_t &t1, const T2_t &t2)
		: t1_(t1), t2_(t2)
	{}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		t1_.output_tag(os, pLogMod, attr);
		t2_.output_tag(os, pLogMod, attr);
		return os;
	}
};

/// Tagger that concatenates 2 tags generated by 2 taggers to produce tags,
/// with a separator char in between.
template <log::Tagger_c T1_t, log::Tagger_c T2_t, char sep = ':'>
class Dual2 {
	T1_t t1_;
	T2_t t2_;
public:
	template<typename Tp1_t, typename Tp2_t>
	Dual2(const Tp1_t &tp_1, const Tp2_t &tp_2)
		: t1_(std::make_from_tuple<T1_t>(tp_1)),
		  t2_(std::make_from_tuple<T2_t>(tp_2))
	{}

	Dual2(const T1_t &t1, const T2_t &t2)
		: t1_(t1), t2_(t2)
	{}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		t1_.output_tag(os, pLogMod, attr);
		os.rdbuf()->sputc(sep);
		t2_.output_tag(os, pLogMod, attr);
		return os;
	}
};

}  // namespace logtag
}  // namespace mul

#endif  // MUL_BASE_LOG_TAGGER_HPP_
