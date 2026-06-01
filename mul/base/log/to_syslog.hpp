/**
@file to_syslog.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE_LOG_TO_SYSLOG_HPP_
#define MUL_BASE_LOG_TO_SYSLOG_HPP_

// #include "mul/base/usp_only.h"

#include <syslog.h>

#include "mul/base/log/ss_buf.hpp"

namespace mul {
namespace log {

namespace _priv {

/// Maps mul log level to syslog priority.
/// Levels 0-7 map directly (eLogLvlFatal=LOG_EMERG through eLogLvlDbg=LOG_DEBUG).
/// Levels > 7 (eLogLvlVerbose, eLogLvlXtra1, eLogLvlXtra2) are clamped to LOG_DEBUG.
inline int to_syslog_priority(int lvl) noexcept {
	return (lvl <= LOG_DEBUG) ? lvl : LOG_DEBUG;
}

/// String-writer that writes to syslog.
class Str2Syslog {
public:
	Str2Syslog() = default;

	inline void write(const LogAttr &attr, std::string &&s) {
		syslog(to_syslog_priority(attr.nLvl_), "%s", s.c_str());
	}

	inline void flush() {}
};
}

/// Log to syslog, buffered per message.
template <Tagger_c Tagger_t = logtag::Empty>
using ToSyslog = SsBufLogger<_priv::Str2Syslog, Tagger_t>;

// LOG_NDELAY | LOG_PID | LOG_PERROR (| LOG_CONS)
/// Initialize syslog with the given tag and options.
inline void to_syslog_init(const char *psTag, int opt = LOG_NDELAY | LOG_PID)
		noexcept
{
	openlog(psTag, opt, LOG_USER);
}

}  // namespace log
}  // namespace mul

#endif  // MUL_BASE_LOG_TO_SYSLOG_HPP_
