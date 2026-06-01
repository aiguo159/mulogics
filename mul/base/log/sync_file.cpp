/*
@file sync_file.cpp

*/

#include <cstdio>
#include <ctime>

#include "sync_file.hpp"

namespace mul {
namespace log {

namespace file {

std::string mk_ts_name(const char *fName, char sep, char sep2)
{
	time_t secs = time(NULL);
	std::string ss = std::string(fName) + sep;
	ss.append(std::to_string(secs));
	if (exists(ss)) {
		int i = 1;
		do {
			std::string sx = ss + sep2 + std::to_string(i);
			if (!exists(sx)) { return sx; }
			i++;
		} while(true);
	}
	return ss;
}

bool mv_to_ts_name(const char *fName, char sep, char sep2)
{
	if (exists(fName)) {
		std::string f2(mk_ts_name(fName, sep, sep2));
		if (rename(fName, f2.c_str()) != 0) {
			return false;
		}
	}
	return true;
}

}  // namespace file

}  // namespace log
}  // namespace mul
