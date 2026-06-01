/**
@file sync_os.hpp

@ingroup mulLog

*/

#ifndef MUL_BASE_LOG_SYNC_OS_HPP_
#define MUL_BASE_LOG_SYNC_OS_HPP_

#include <mutex>

#include "mul/base/defs.hpp"
#include "mul/base/log/ss_buf.hpp"

namespace mul {
namespace log {

/// Log to std::ostream directly.
/// This is only suitable for logging in a single thread; when this logger is
/// used in a multi-thread program, output from different threads may be
/// inter-mixed.
/// This is slower than the buffered version, SyncOsBuf.
template <Tagger_c Tagger_t = logtag::Empty>
class SyncOs : public Logger {

	NO_COPY_ASSIGN_MV_T(SyncOs, Tagger_t);

	struct _Stream : public LogStrm, public std::ostream {
		_Stream(std::streambuf *sb) : std::ostream{sb} {}

		virtual ~_Stream() = default;

		LogStrm::OutStream_t & operator()() final { return *this; }

		void eol() final {
			*this << "\n";
		}
	};

	std::ostream &os_;
	std::string_view sep_;
	Tagger_t tagger_;
	_Stream strm_;

public:
	typedef _Stream LogStrm_t;

	template<class ... Types>
	SyncOs(std::ostream &os ARG_BORROW,
			const std::string_view &sep ARG_USE_ONCE, Types&& ... args)
		: os_{os}, sep_{sep},
		tagger_{std::forward<Types>(args)...}, strm_{os_.rdbuf()}
	{}

	virtual ~SyncOs() = default;

	LogStrm *log_strm(const LogModule *pLogMod, const LogAttr &attr) final
	{
		tagger_.output_tag(os_, pLogMod, attr);
		os_ << sep_;
		return &strm_;
	}

	void flush() final {
		os_ << std::flush;
	}
};

/// Log to std::ostream directly, with mutex lock to guarantee ordering.
/// This is slower than the buffered version, SyncOsBufMx.
template <Tagger_c Tagger_t = logtag::Empty>
class SyncOsMx : public Logger {

	NO_COPY_ASSIGN_MV_T(SyncOsMx, Tagger_t);

	struct _Stream : public LogStrm, public std::ostream {
		std::mutex &mtx_;

		_Stream(std::streambuf *sb, std::mutex &mtx)
			: std::ostream(sb), mtx_(mtx)
		{}

		virtual ~_Stream() = default;

		LogStrm::OutStream_t & operator()() final { return *this; }

		void eol() final REL_LOCK(mtx_) {
			*this << "\n";
			mtx_.unlock();
		}
	};

	std::mutex mtx_;
	std::ostream &os_ XLOCK_BY(mtx_);
	std::string_view sep_;
	Tagger_t tagger_;
	_Stream strm_;

public:
	typedef _Stream LogStrm_t;

	template<class ... Types>
	SyncOsMx(std::ostream &os, const std::string_view &sep, Types&& ... args)
		: os_(os), sep_(sep), tagger_(std::forward<Types>(args)...),
		strm_(os_.rdbuf(), mtx_)
	{}

	virtual ~SyncOsMx() = default;

	LogStrm *log_strm(const LogModule *pLogMod, const LogAttr &attr) final
			ACQ_LOCK(mtx_)
	{
		mtx_.lock();
		tagger_.output_tag(os_, pLogMod, attr);
		os_ << sep_;
		return &strm_;
	}

	void flush() final EXCL_LOCK(mtx_) {
		std::lock_guard<std::mutex> lk(mtx_);
		os_ << std::flush;
	}
};

namespace _priv {

/// String-writer that writes to an std::ostream.
class Str2Os {

	NO_COPY_ASSIGN_MV(Str2Os);

	std::ostream &os_;

public:
	Str2Os(std::ostream &os) : os_(os)
	{}

	inline void write(const LogAttr &, std::string &&s) {
		os_.rdbuf()->sputn(s.data(), static_cast<std::streamsize>(s.size()));
	}

	inline void flush() {
		os_ << std::flush;
	}

	//std::ostream &os() { return os_; }
};

/// String-writer that writes to an std::ostream, with mutex lock to guarantee
/// ordering.
class Str2OsMx {

	NO_COPY_ASSIGN_MV(Str2OsMx);

	std::mutex mtx_;
	std::ostream &os_;

public:
	Str2OsMx(std::ostream &os) : os_(os)
	{}

	inline void write(const LogAttr &, std::string &&s) {
		std::lock_guard<std::mutex> lk(mtx_);
		os_.rdbuf()->sputn(s.data(), static_cast<std::streamsize>(s.size()));
	}

	inline void flush() {
		std::lock_guard<std::mutex> lk(mtx_);
		os_ << std::flush;
	}
};

}

/// Log to std::ostream, buffered per message.
/// Depending on the implementation of the underlying ostream, data race (lead
/// to corrupted output) may or may not happen when used in a multi-threaded
/// program.
template <Tagger_c Tagger_t = logtag::Empty>
using SyncOsBuf = SsBufLogger<_priv::Str2Os, Tagger_t>;

/// Log to std::ostream, buffered per message, with mutex lock to guard
/// access to ostream.
template <Tagger_c Tagger_t = logtag::Empty>
using SyncOsBufMx = SsBufLogger<_priv::Str2OsMx, Tagger_t>;

}  // namespace log
}  // namespace mul

#endif  // MUL_BASE_LOG_SYNC_OS_HPP_
