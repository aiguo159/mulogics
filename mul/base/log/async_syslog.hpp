/**
@file async_syslog.hpp

@ingroup mulLog

Asynchronous syslog logger that queues log messages and writes them to syslog
via a dedicated background thread.

*/

#ifndef MUL_BASE_LOG_ASYNC_SYSLOG_HPP_
#define MUL_BASE_LOG_ASYNC_SYSLOG_HPP_

#include "mul/base/log/async_writer.hpp"
#include "mul/base/log/to_syslog.hpp"

namespace mul {
namespace log {

/// Async syslog logger: logs to syslog with background writer thread,
/// using dropping policy to avoid blocking logging threads.
/// @tparam Tagger_t Type of tag generator.
/// @tparam QueueSize Maximum number of messages in the queue.
template <Tagger_c Tagger_t = logtag::Empty, std::size_t QueueSize = 10000>
using AsyncToSyslog = SsBufLogger<
		AsyncQuedWriter<_priv::Str2Syslog, DroppingQuPolicy<QueueSize>>,
		Tagger_t>;

/// Async syslog logger with blocking policy.
/// Blocks logging threads when queue is full (no message loss).
/// @tparam Tagger_t Type of tag generator.
/// @tparam QueueSize Maximum number of messages in the queue.
template <Tagger_c Tagger_t = logtag::Empty, std::size_t QueueSize = 10000>
using AsyncToSyslogBlocking = SsBufLogger<
		AsyncQuedWriter<_priv::Str2Syslog, BlockingQuPolicy<QueueSize>>,
		Tagger_t>;

}  // namespace log
}  // namespace mul

#endif  // MUL_BASE_LOG_ASYNC_SYSLOG_HPP_
