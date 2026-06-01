#include <iostream>
#include <time.h>
#include <sys/time.h>
#include <string_view>
#include <sstream>

template<typename OutStream = std::ostream>
class _Logger {
public:
	typedef OutStream OutStream_t;

	_Logger()
	{}

	virtual ~_Logger() = default;

	/// Get the output stream to write log to.
	virtual OutStream_t &log_strm(const std::string_view &name, int lvl,
			const char *psFile, const char *psFn, int nLine) = 0;

	/// Mark end of a log message.
	virtual void eol() {}

	/// Flush buffered log messages.
	virtual void flush() {}
};

struct TagNull {
	class _Tag {
		friend std::ostream& operator << (
				std::ostream &os, const TagNull::_Tag &);
	};

	typedef _Tag Tag_t;

	Tag_t operator () (const std::string_view &name, int lvl) {
		return _Tag();
	}
};

inline std::ostream& operator << (std::ostream &os, const TagNull::_Tag &)
{ return os; }

struct TagNameLvl {
	class _Tag {
		const std::string_view name_;
		const std::string_view sep_;
		int lvl_;

	public:
		_Tag(const std::string_view &name, const std::string_view &sep, int lvl)
			: name_(name), sep_(sep), lvl_(lvl)
		{}

		friend std::ostream& operator << (
				std::ostream &os, const TagNameLvl::_Tag &t);
	};

	typedef _Tag Tag_t;

	const std::string_view sep_;

	TagNameLvl(const std::string_view &sep = ":") : sep_(sep) {}

	Tag_t operator () (const std::string_view &name, int lvl) {
		return _Tag(name, sep_, lvl);
	}
};

inline std::ostream& operator << (std::ostream &os, const TagNameLvl::_Tag &t)
{
	os << t.name_ << t.sep_ << t.lvl_;
	return os;
}

template <typename Tagger_t = TagNull>
class Logger : public _Logger<std::stringstream> {
	std::stringstream ss_;
	Tagger_t tagger_;
public:

	template<class ... Types>
	Logger(Types ... args) : tagger_(args...) {}

	virtual ~Logger() = default;

	OutStream_t &log_strm(const std::string_view &name, int lvl,
			const char *psFile, const char *psFn, int nLine) {
		ss_.str("");
		ss_ << tagger_(name, lvl);
		return ss_;
	}

	const std::string get() const { return ss_.str(); }
};

static uint64_t GetTimeInUs()
{
	struct timeval tv;
	gettimeofday(&tv,NULL);
	return tv.tv_sec*(uint64_t)1000000+tv.tv_usec;
}

int main(int argc, const char *argv[])
{
	int nc = 0;
	if (argc > 1) { sscanf(argv[1], "%d", &nc); }
	if (nc < 1) { nc = 10000; }

	Logger<TagNameLvl> lg;

	const char *name = "MUL";

	uint64_t t0 = GetTimeInUs();
	lg.log_strm(name, 5, ) << "something important: " << t0 << ", more\n";
	std::cout << lg.get();
	for (int i = 0; i < nc; ++i) {
		lg.log_strm(name, 5) << "something important: " << i << ", more\n";
	}
	printf("time : %dus\n", (int)(GetTimeInUs() - t0));

	return 0;
}
