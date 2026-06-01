/**
@file ftrace.hpp

@ingroup mulLog

*/

#ifndef MUL_BASE_LOG_FTRACE_HPP_
#define MUL_BASE_LOG_FTRACE_HPP_

#include <sstream>
#include <string>

#include "mul/base/defs.hpp"
#include "mul/base/log.hpp"
#include "mul/base/log/tagger.hpp"

namespace mul {

namespace ftr {

//#define MUL_FTRACE_PP

#ifdef MUL_FTRACE_PP

enum class FtraceAct {
	fnEnter,
	fnExit,
	logMssg
};

struct FtraceAttr : public LogAttr {
	FtraceAct act_;

	FtraceAttr(const char *psFile, const char *psFn, int line, int lvl,
			FtraceAct act)
		: LogAttr{psFile, psFn, line, lvl}, act_{act}
	{}
};

struct Ftrace {
	static inline thread_local int callDepth_{0};

	LogModule *pMod_;

	FtraceAttr tagAttr_;

	std::string sExitMsg_;

//public:
	inline bool shall_log() const {
		return callDepth_ <= pMod_->log_lvl();
	}

	Ftrace(LogModule *pMod, const char *psFile, const char *psFn, int line)
			noexcept : pMod_{pMod},
			tagAttr_{psFile, psFn, line, ++callDepth_, FtraceAct::fnEnter}
	{}

	~Ftrace() {
		if (shall_log()) {
			tagAttr_.act_ = FtraceAct::fnExit;
			auto *mls = pMod_->mod_logger()->log_strm(pMod_, tagAttr_);
			if (sExitMsg_.size() > 0) {
				(*mls)() << sExitMsg_;
			}
			mls->eol();
		}
		--callDepth_;
	}

	NO_COPY_ASSIGN_MV(Ftrace);
};

#define MUL_TRPP_ENTER(__pMod, ...)  \
	::mul::ftr::Ftrace _mulFtracePpInst_{__pMod, __FILE__, __func__, __LINE__};\
	do {  \
		mul::ftr::Ftrace &trp{_mulFtracePpInst_};\
		if (trp.shall_log()) {  \
			auto *mls = trp.pMod_->mod_logger()->log_strm(  \
					trp.pMod_, trp.tagAttr_);  \
			{ (*mls) __VA_ARGS__; }  \
			mls->eol();  \
		}  \
	} while (0)

#define MUL_TRPP_MSSG(__pMod, ...)  \
	do {  \
		::mul::ftr::Ftrace &trp{_mulFtracePpInst_};  \
		if (trp.shall_log()) {  \
			const ::mul::ftr::FtraceAttr ftAttr{__FILE__, __func__,  \
					__LINE__, trp.callDepth_, ::mul::ftr::FtraceAct::logMssg}; \
			auto *mls = trp.pMod_->mod_logger()->log_strm(trp.pMod_, ftAttr);  \
			(*mls) __VA_ARGS__;  \
			mls->eol();  \
		}  \
	} while (0)

#define MUL_TRPP_ON_EXIT(__pMod, ...)  \
	do {  \
		if (_mulFtracePpInst_.shall_log()) {  \
			std::ostringstream ss; ss __VA_ARGS__;  \
			_mulFtracePpInst_.sExitMsg_ = ss.str();  \
			_mulFtracePpInst_.tagAttr_.nLine_ = __LINE__;  \
		}  \
	} while (0)

#define MUL_TRPP_GET_DEPTH() (::mul::ftr::Ftrace::callDepth_)

/// Code segment for function call tracing only.
#define MUL_TRPP_ONLY(__s) __s;

/// Tagger that generates tags in the format of "[>|<|@]depth:fn_name".
template<typename Sep_t = char, const Sep_t sep = logtag::_ch::colon>
struct TagFnNameDepth {

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		const FtraceAttr *pX = reinterpret_cast<const FtraceAttr*>(&attr);
		switch (pX->act_) {
		case FtraceAct::fnEnter:
			os << '>';
			break;
		case FtraceAct::fnExit:
			os << '<';
			break;
		case FtraceAct::logMssg:
			// fall-through intended.
		default:
			os << '@';
			break;
		}
		os << attr.nLvl_ << sep << attr.psFn_;
		return os;
	}
};

/// Tagger that generates tags in the format of
/// [>|<|@]depth:modu_name:fn_name".
template<typename Sep_t = char, const Sep_t sep = logtag::_ch::colon>
struct TagNamesDepth {

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		const FtraceAttr *pX = reinterpret_cast<const FtraceAttr*>(&attr);
		switch (pX->act_) {
		case FtraceAct::fnEnter:
			os << '>';
			break;
		case FtraceAct::fnExit:
			os << '<';
			break;
		case FtraceAct::logMssg:
			// fall-through intended.
		default:
			os << '@';
			break;
		}
		os << attr.nLvl_ << sep << pLogMod->name() << sep << attr.psFn_;
		return os;
	}
};

/// Tagger that outputs an indentation string based on depth.
template<typename Sep_t = char, const Sep_t ind = ' '>
struct IndentByDepth {

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		for (unsigned int i = 1; i < attr.nLvl_; ++i) {
			os << ind;
		}
		return os;
	}
};

/// Tagger that outputs an indentation string based on depth followed by
/// another tag.
template<log::Tagger_c Tag_t, typename Sep_t = char, const Sep_t ind = ' '>
struct IndentedTag : public Tag_t {

	template <class ... Types>
	IndentedTag(Types&& ... args) : Tag_t{std::forward<Types>(args)...}
	{}

	inline std::ostream &output_tag(std::ostream &os,
			const LogModule *pLogMod, const LogAttr &attr) const
	{
		for (int i = 1; i < attr.nLvl_; ++i) {
			os << ind;
		}
		return Tag_t::output_tag(os, pLogMod, attr);
	}
};


using TagFnNameDepth_ = TagFnNameDepth<>;
using TagNamesDepth_ = TagNamesDepth<>;

static inline const char _sDblSpace[] = "  ";
using IndentFnNameDepth =
		IndentedTag<TagFnNameDepth_, const char *, &_sDblSpace[0]>;
using IndentNamesDepth =
		IndentedTag<TagNamesDepth_, const char *, &_sDblSpace[0]>;

inline GLOBAL_VAR LogModule _g_dftLogMod
		{"FTR", "default function-call tracing log module"};

inline LogModule *mod_() {
	return &_g_dftLogMod;
}

#else

#define MUL_TRPP_SHALL_LOG(mod) (false)

#define MUL_TRPP_ENTER(__pMod, ...) do{}while(0)

#define MUL_TRPP_MSSG(__pMod, ...) do{}while(0)

#define MUL_TRPP_ON_EXIT(__pMod, ...) do{}while(0)

#define MUL_TRPP_GET_DEPTH() (0)

#define MUL_TRPP_ONLY(...)

#endif  // MUL_FTRACE_PP

}  // namespace ftr
}  // namespace mul

#endif  // MUL_BASE_LOG_FTRACE_HPP_
