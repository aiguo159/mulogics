/**
@file sync_file.hpp

@ingroup mulLog

*/

#ifndef MUL_BASE_LOG_SYNC_FILE_HPP_
#define MUL_BASE_LOG_SYNC_FILE_HPP_

#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>

#include "mul/base/defs.hpp"
#include "mul/base/log/ss_buf.hpp"

namespace mul {
namespace log {

namespace file {

enum class Opt {
	append,
	truncate,
	rename
};

/// Returns true if the given file exists.
inline bool exists(const std::string &fName)
{
	std::ifstream f(fName.c_str());
	return f.good();
}

/// Returns a file name based on given fName -- with ".time_stamp" appended.
std::string mk_ts_name(const char *fName, char sep = '.', char sep2 = '_');

/// Renames the given file to "fName.time_stamp".
bool mv_to_ts_name(const char *fName, char sep = '.', char sep2 = '_');

}  // namespace file

/// String-writer that writes to a file, with configurable lock type.
/// @tparam LockType Type of lock to use (std::mutex or NoLock).
///	  Use NoLock when external synchronization is guaranteed
///   (e.g., when wrapped by AsyncQuedWriter which uses single thread).
template <typename LockType = std::mutex>
class Str2FileT {

	NO_COPY_ASSIGN(Str2FileT);

public:
	// Move constructor - default-constructs a new mutex (mutexes can't be moved)
	Str2FileT(Str2FileT&& other) noexcept
		: mtx_(), fName_(std::move(other.fName_)),
		  good_(other.good_), fOs_(std::move(other.fOs_))
	{
		other.good_ = false;
	}

	// Move assignment - default-constructs a new mutex (mutexes can't be moved)
	Str2FileT& operator=(Str2FileT&& other) noexcept {
		if (this != &other) {
			close_file();
			fName_ = std::move(other.fName_);
			good_ = other.good_;
			fOs_ = std::move(other.fOs_);
			other.good_ = false;
		}
		return *this;
	}

protected:
	/// Null output stream that discards all output. Used when file is not open.
	struct NullOStrm : public LogStrm::OutStream_t {
		// Must initialize std::ostream base with nullptr to avoid undefined
		// behavior caused by uninitialized std::ostream base class.
		NullOStrm() : LogStrm::OutStream_t(nullptr) {}
	};

	mutable LockType mtx_;

	// Name (may including path) of file.
	std::string fName_;

	// Flag to indicate if file has been opened successfully for writing logs.
	bool good_  XLOCK_BY(mtx_);

	// Pointer to either an std::ofstream of the opened file, or a NullOStrm
	// if failed to open the log file.
	std::unique_ptr<std::ostream> fOs_  XLOCK_BY(mtx_);

	inline void close_file() WITH_LOCK(mtx_) {
		if (good_ && fOs_) {
			// good_ == true implies fOs_ is an std::ofstream, not NullOStrm
			static_cast<std::ofstream*>(fOs_.get())->close();
			good_ = false;
		}
	}

	void open_file(const std::string &fName,
			file::Opt opt = file::Opt::append) WITH_LOCK(mtx_)
	{
		close_file();

		switch (opt) {
		case file::Opt::rename:
			{
				if (!file::mv_to_ts_name(fName.c_str())) {
					_MUL_LOG_FAILSAFE_WRITE_ERR(
							"logger SyncFile: failed to move existing file: %s",
							fName.c_str());
				}
			}
			[[fallthrough]];
		case file::Opt::truncate:
			fOs_.reset(new std::ofstream(fName, std::ios_base::trunc));
			break;

		case file::Opt::append:
			[[fallthrough]];
		default:
			fOs_.reset(new std::ofstream(fName, std::ios_base::app));
		}

		if (fOs_.get() && fOs_->good()) {
			good_ = true;
		} else {
			_MUL_LOG_FAILSAFE_WRITE_ERR(
					"logger SyncFile: failed to open file: %s", fName.c_str());
			fOs_.reset(new NullOStrm());
			good_ = false;
		}
	}

public:

	Str2FileT() : fName_(), good_(false), fOs_(new NullOStrm())
	{}

	Str2FileT(file::Opt opt, const std::string &fName)
		: fName_(fName), good_(false)
	{
		if (!fName_.empty()) {
			open_file(fName_, opt);
		}
	}

	virtual ~Str2FileT() EXCL_LOCK(mtx_) {
		std::lock_guard<LockType> lk(mtx_);
		close_file();
	}

	inline void write(const LogAttr &, std::string &&s) EXCL_LOCK(mtx_) {
		std::lock_guard<LockType> lk(mtx_);
		if (auto *sb = fOs_->rdbuf())
			sb->sputn(s.data(), static_cast<std::streamsize>(s.size()));
	}

	inline void flush() EXCL_LOCK(mtx_) {
		std::lock_guard<LockType> lk(mtx_);
		*fOs_ << std::flush;
		// Update good_ to reflect stream state after flush
		good_ = fOs_->good();
	}

	const char *file_name() const {
		return fName_.c_str();
	}

	/// Returns true if file stream is good for write.
	/// Checks the actual stream state, not just cached flag.
	bool good() const EXCL_LOCK(mtx_) {
		std::lock_guard<LockType> lk(mtx_);
		return good_ && fOs_ && fOs_->good();
	}

	inline virtual bool set_file(const std::string &fName,
			file::Opt opt = file::Opt::append) EXCL_LOCK(mtx_)
	{
		if (fName.empty()) { return false; }

		std::lock_guard<LockType> lk(this->mtx_);
		open_file(fName, opt);
		this->fName_ = fName;
		return good_;
	}

	inline virtual bool roll_file() EXCL_LOCK(mtx_) {
		std::lock_guard<LockType> lk(mtx_);
		if (fName_.empty()) { return false; }
		open_file(fName_, file::Opt::rename);
		return good_;
	}
};

/// String-writer with mutex lock (thread-safe).
using Str2File = Str2FileT<std::mutex>;

/// String-writer without lock (for use when external sync is guaranteed).
using Str2FileNoLock = Str2FileT<mul::NoLock>;

/// String-writer that writes to a file with configurable lock type,
/// and automatically rolls the file when its size reaches a given limit.
/// @tparam LockType Type of lock to use (std::mutex or NoLock).
template <typename LockType = std::mutex>
class Str2FileRollBySzT : public Str2FileT<LockType> {

	NO_COPY_ASSIGN_MV(Str2FileRollBySzT);

	using Base = Str2FileT<LockType>;

private:
	uint64_t rollSz_;
	uint64_t totWrite_;
	uint64_t fileWrite_;

protected:

	inline void _roll_file() WITH_LOCK(Base::mtx_) {
		totWrite_ += fileWrite_;
		this->open_file(this->fName_, file::Opt::rename);
		fileWrite_ = 0;
	}

public:

	Str2FileRollBySzT(uint64_t rollSz)
		: rollSz_(rollSz), totWrite_(0), fileWrite_(0)
	{}


	Str2FileRollBySzT(
			file::Opt opt, const std::string &fName, uint64_t rollSz)
		: Base{opt, fName}, rollSz_(rollSz), totWrite_(0), fileWrite_(0)
	{}

	virtual ~Str2FileRollBySzT() = default;

	inline void write(const LogAttr &, std::string &&s) EXCL_LOCK(Base::mtx_) {
		std::lock_guard<LockType> lk(this->mtx_);
		if (fileWrite_ >= rollSz_) {
			_roll_file();
		}
		fileWrite_ += s.size();
		if (auto *sb = this->fOs_->rdbuf())
			sb->sputn(s.data(), static_cast<std::streamsize>(s.size()));
	}

	// note: if Opt is APPEND, size of existing file is not checked.
	// @todo: check existing file size and set fileWrite_.
	// option: disable APPEND, either rename or truncate.
	inline bool set_file(const std::string &fName,
			file::Opt opt = file::Opt::rename) override
		EXCL_LOCK(Base::mtx_)
	{
		if (fName.empty()) { return false; }

		std::lock_guard<LockType> lk(this->mtx_);
		fileWrite_ = 0;
		totWrite_ = 0;
		this->open_file(fName, opt);
		this->fName_ = fName;
		return this->good_;
	}

	inline bool roll_file() override EXCL_LOCK(Base::mtx_) {
		std::lock_guard<LockType> lk(this->mtx_);
		_roll_file();
		return this->good_;
	}

	uint64_t roll_sz() const {
		return rollSz_;
	}

	/// Returns the # of bytes has been written into the current file.
	uint64_t file_written() const {
		return fileWrite_;
	}

	/// Returns the total # of bytes has been written.
	uint64_t total_written() const {
		std::lock_guard<LockType> lk(this->mtx_);
		return totWrite_ + fileWrite_;
	}
};

/// String-writer with roll-by-size and mutex lock (thread-safe).
using Str2FileRollBySz = Str2FileRollBySzT<std::mutex>;

/// String-writer with roll-by-size, without lock (for external sync).
using Str2FileRollBySzNoLock = Str2FileRollBySzT<mul::NoLock>;

/// Log to a file, buffered per message, mutex used to guard writes.
/// @tparam Tagger_t: type of tag generator.
template <Tagger_c Tagger_t = logtag::Empty>
using SyncFile = SsBufLogger<Str2File, Tagger_t>;

/// Log to a file, file will be automatically rolled when its size reaches
/// a given limit.
/// @tparam Tagger_t: type of tag generator.
template <Tagger_c Tagger_t = logtag::Empty>
using SyncFileRollBySz = SsBufLogger<Str2FileRollBySz, Tagger_t>;

}  // namespace log
}  // namespace mul

#endif  // MUL_BASE_LOG_SYNC_FILE_HPP_
