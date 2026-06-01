/**
@file async_writer.hpp

@ingroup mulLog

Asynchronous log writer that queues log messages and writes them
in a dedicated background thread, reducing contention in logging threads.

*/

#ifndef MUL_BASE_LOG_ASYNC_WRITER_HPP_
#define MUL_BASE_LOG_ASYNC_WRITER_HPP_

#include <atomic>
#include <semaphore>
#include <cstdint>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

#include "mul/base/defs.hpp"
#include "mul/base/pool_alloc.hpp"
#include "mul/base/work_qu.hpp"
#include "mul/base/log/ss_buf.hpp"

namespace mul {
namespace log {

using LogMssg_t = std::string;

template <typename T>
using PoolAllocMtx = PoolAlloc<T, std::mutex>;

/// Log message processor that wraps a Writer and processes LogMssg_t messages
/// by forwarding them to the Writer.
/// @tparam Writer_t The type of the underlying writer.
template <Writer_c Writer_t>
struct LogMssgProc : public Writer_t, public mul::qu_proc::Noop<LogMssg_t>
{
	/// Default constructor.
	LogMssgProc() = default;

	/// @param args Arguments forwarded to the Writer constructor.
	/// Disabled when called with a single LogMssgProc argument (to avoid
	/// hijacking copy/move).
	template<class ... Types,
			typename = std::enable_if_t<!(sizeof...(Types) == 1 &&
					(std::is_same_v<std::decay_t<Types>, LogMssgProc> && ...))>>
	explicit LogMssgProc(Types&& ... args)
		: Writer_t(std::forward<Types>(args)...)
	{}

	/// Processes queued message.
	inline void proc(LogMssg_t &&m) {
		// Dummy LogAttr for writer - just ignore it here.
		static const LogAttr dummyAttr{"", "", 0, 0};
		Writer_t::write(dummyAttr, std::move(m));
	}

	inline void flush() {
		Writer_t::flush();
	}
};

/// Asynchronous log writer that queues messages and writes them
/// in a dedicated background thread.
template <Writer_c Writer_t, HasUname_c QuName = EmptyUname,
		class QuPolicy = qu_policy::None,
		template<typename> typename Allocator_t = std::allocator>
class AsyncQuedWriter : public WorkQu<LogMssg_t, LogMssgProc<Writer_t>,
		qu_proc::DummyObsvr<LogMssg_t>, QuPolicy, QuName, Allocator_t>
{
	using WorkQu_t = WorkQu<LogMssg_t, LogMssgProc<Writer_t>,
			qu_proc::DummyObsvr<LogMssg_t>, QuPolicy,
			QuName, Allocator_t>;

public:
	template<class ... Types>
	explicit AsyncQuedWriter(Types&& ... args)
		: WorkQu_t{qu_proc::OnStopPolicy::discard,
			std::make_tuple(std::forward<Types>(args)...),
			std::make_tuple(), std::make_tuple()}
	{}

	inline void write(const LogAttr &, std::string &&s) {
		WorkQu_t::template enq<std::string>(std::move(s));
	}

	inline void flush() {
		WorkQu_t::template LogMssgProc<Writer_t>::flush();
	}
};

}  // namespace log
}  // namespace mul

#endif  // MUL_BASE_LOG_ASYNC_WRITER_HPP_
