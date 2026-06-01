/**
@file async_file.hpp

@ingroup mulLog

Asynchronous file logger that queues log messages and writes them
in a dedicated background thread.

*/

#ifndef MUL_BASE_LOG_ASYNC_FILE_HPP_
#define MUL_BASE_LOG_ASYNC_FILE_HPP_

#include "mul/base/log/async_writer.hpp"
#include "mul/base/log/sync_file.hpp"

namespace mul {
namespace log {

/// Async file logger: logs to file with background writer thread.
/// Uses Str2FileNoLock since AsyncQuedWriter provides single-threaded access.
/// @tparam Tagger_t Type of tag generator.
template <Tagger_c Tagger_t = logtag::Empty, HasUname_c QuName = EmptyUname>
using AsyncFile = SsBufLogger<AsyncQuedWriter<Str2FileNoLock, QuName>,
		Tagger_t>;

/// Async file logger with roll-by-size and dropping policy.
/// Uses Str2FileRollBySzNoLock since AsyncQuedWriter provides single-threaded
/// access.
/// @tparam Tagger_t Type of tag generator.
template <Tagger_c Tagger_t = logtag::Empty, HasUname_c QuName = EmptyUname>
using AsyncFileRollBySz = SsBufLogger<
		AsyncQuedWriter<Str2FileRollBySzNoLock, QuName>,
		Tagger_t>;

}  // namespace log
}  // namespace mul

#endif  // MUL_BASE_LOG_ASYNC_FILE_HPP_
