/*
@file sync_os_perf.cpp

*/

#include <memory>
#include <mutex>
#include <thread>

#include "mul/base/log/sync_file.hpp"
#include "mul/base/log/sync_os.hpp"
#include "mul/base/log/tag_ts.hpp"
#include "mul/base/log/tagger.hpp"

using namespace mul;
using namespace mul::log;

template <typename Tagger_t = logtag::Empty>
class LogToBufOnly : public Logger {
public:
	class SinkLogStrm : public LogStrm {
		LogToBufOnly<Tagger_t> &logger_;
		std::stringstream ssOut_;

	public:
		SinkLogStrm(LogToBufOnly<Tagger_t> &lg, const LogModule *pLogMod,
				const LogAttr &attr) : logger_(lg) {
			lg.tagger().output_tag(ssOut_, pLogMod, attr);
			ssOut_ << lg.sep();
		}
		virtual ~SinkLogStrm() = default;

		LogStrm::OutStream_t & operator()() final { return ssOut_; }

		void eol() final {
			ssOut_ << "\n";
			logger_.write(ssOut_.str());
			delete this;
		}
	};

private:
	std::string_view sep_;
	Tagger_t tagger_;
public:

	template<class ... Types>
	LogToBufOnly(const std::string_view &sep, Types&& ... args)
		: sep_(sep), tagger_{std::forward<Types>(args)...}
	{}

	virtual ~LogToBufOnly() = default;

	LogStrm *log_strm(const LogModule *pLogMod, const LogAttr &attr) final
	{
		return new SinkLogStrm(*this, pLogMod, attr);
	}

	void flush() final {
		;
	}

	inline Tagger_t &tagger() { return tagger_; }

	inline const std::string_view &sep() const { return sep_; }

	inline void write(const std::string &s) {
		;
	}
};

void write_log_n(int n, int nx = 101)
{
	for (int i = 0; i < n; ++i) {
		MLOG_(eLogLvlInfo, () << "ok " << 123 << ": test");
		MLOG_(eLogLvlError, () << "just a test: " << nx++);
		MLOG_(eLogLvlWarning, () << "just a test: " << nx++);
		MLOG_(eLogLvlNotice, () << "just a test: " << nx++);
		MLOG_(eLogLvlInfo, () << "just a test: " << nx++);
		MLOG_(eLogLvlDbg, () << "just a test: " << nx++);
		MLOG_(eLogLvlVerbose, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra1, () << "just a test: " << nx++);
		MLOG_(eLogLvlXtra2, () << "just a test: " << nx++);
		MLOG_(eLogLvlLowest, () << "just a test: " << nx++);
		MLOG_buf(mul::log::mod_(), eLogLvlInfo, &nx, 39, () << "test buffer");
	}
}

void write_log_c(int n, int nx = 101)
{
	for (int i = 0; i < n; ++i) {
		MLOG_(eLogLvlInfo, .cfl("ok %d: test", 123));
		MLOG_(eLogLvlError, .cfl("just a test: %d", nx++));
		MLOG_(eLogLvlWarning, .cfl("just a test: %d", nx++));
		MLOG_(eLogLvlNotice, .cfl("just a test: %d", nx++));
		MLOG_(eLogLvlInfo, .cfl("just a test: %d", nx++));
		MLOG_(eLogLvlDbg, .cfl("just a test: %d", nx++));
		MLOG_(eLogLvlVerbose, .cfl("just a test: %d", nx++));
		MLOG_(eLogLvlXtra1, .cfl("just a test: %d", nx++));
		MLOG_(eLogLvlXtra2, .cfl("just a test: %d", nx++));
		MLOG_(eLogLvlLowest, .cfl("just a test: %d", nx++));
		MLOG_buf(mul::log::mod_(), eLogLvlInfo, &nx, 39,
				.cfl("test buffer"));
	}
}

using namespace mul;
using namespace mul::log;

int main(int argc, const char *argv[])
{
	int cnt = 10;
	if (argc > 2) { sscanf(argv[2], "%d", &cnt); }

	int tx = 0;
	if (argc > 1) { sscanf(argv[1], "%d", &tx); }

	auto *t_fn = write_log_n;

	switch (tx) {
		case 1: {
			auto l2c = std::make_shared<SyncOs<mul::logtag::FileLine_>>(
					std::cout, ": ");
			mul::log::mod_()->set_logger(l2c, l2c);
		}
		break;
		case 2: {
			auto l2c = std::make_shared<SyncOsMx<mul::logtag::FileLine_>>(
					std::cout, ": ");
			mul::log::mod_()->set_logger(l2c, l2c);
		}
		break;
		case 3: {
			auto l2c = std::make_shared<SyncFile<mul::logtag::FileLine_>>(
				": ", mul::logtag::FileLine_{},
				file::Opt::truncate, "l2f_1.log");
			mul::log::mod_()->set_logger(l2c, l2c);
		}
		break;
		case 4: {
			auto l2c = std::make_shared<SyncOsBufMx<mul::logtag::FileLine_>>(
				": ", mul::logtag::FileLine_{}, std::ref(std::cout));
			mul::log::mod_()->set_logger(l2c, l2c);
		}
		break;
		case 5: {
			auto l2c = std::make_shared<SyncOsBufMx<mul::logtag::FileLine_>>(
				": ", mul::logtag::FileLine_{}, std::ref(std::cout));
			mul::log::mod_()->set_logger(l2c, l2c);
			t_fn = write_log_c;
		}
		break;
		case 6: {
			auto l2c = std::make_shared<SyncFile<mul::logtag::FileLine_>>(
				": ", mul::logtag::FileLine_{},
				file::Opt::truncate, "l2f_1.log");
			mul::log::mod_()->set_logger(l2c, l2c);
			t_fn = write_log_c;
		}
		break;
		case 7: {
			mul::log::mod_()->set_logger(
					mul::log::null_logger(), mul::log::null_logger());
		}
		break;
		case 8: {
			mul::log::mod_()->set_logger(
					mul::log::null_logger(), mul::log::null_logger());
			t_fn = write_log_c;
		}
		break;
		case 9: {
			auto l2c = std::make_shared<LogToBufOnly<>>(": ");
			mul::log::mod_()->set_logger(l2c, l2c);;
		}
		break;
		case 10: {
			auto l2c = std::make_shared<LogToBufOnly<>>(": ");
			mul::log::mod_()->set_logger(l2c, l2c);
			t_fn = write_log_c;
		}
		break;
		case 11: {
			auto l2c = std::make_shared<
					SyncFileRollBySz<mul::logtag::FileLine_>>(
							": ", mul::logtag::FileLine_{},
							file::Opt::rename, "l2f_1.log", 102400000);
			mul::log::mod_()->set_logger(l2c, l2c);
		}
		break;
		case 12: {
			auto l2c = std::make_shared<SyncFileRollBySz<
					mul::logtag::EpochTs2<mul::logtag::FileLine_>>>(
							": ",
							mul::logtag::EpochTs2<mul::logtag::FileLine_>{},
							file::Opt::rename, "l2f_2.log", 102400000);
			mul::log::mod_()->set_logger(l2c, l2c);
		}
		break;
		default: {
			auto l2c = std::make_shared<
					mul::log::SyncOsBuf<mul::logtag::FileLine_>>(
								": ", mul::logtag::FileLine_{},
								std::ref(std::cout)
					);
			mul::log::mod_()->set_logger(l2c, l2c);
		}
	}

	mul::log::mod_()->set_lvl(eLogLvlDbg, eLogLvlDbg);

	std::thread t1(t_fn, cnt, 101);
	std::thread t2(t_fn, cnt, 201);
	std::thread t3(t_fn, cnt, 301);
	std::thread t4(t_fn, cnt, 401);
	t1.join();
	t2.join(); t3.join(); t4.join();

	return 0;
}
