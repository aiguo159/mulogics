/*
@file str_to.cpp

*/

#include "mul/base/str_to.hpp"

#include <cerrno>
#include <cstdlib>

// Need to clear errno before calling strtoXX() since strtoXX() may not.
#define __STR_TO_V(str, len, v_statement)  \
	char *pEnd;  \
	errno = 0;  \
	v_statement;  \
	if ((pEnd - str) != len) {  \
		return false;  \
	}  \
	if (errno == ERANGE) {  \
		return false;  \
	}  \
	return true;

namespace mul {

bool str_to(const char *str, unsigned int len, long &n)
{
	__STR_TO_V(str, len, n = strtol(str, &pEnd, 0));
}

bool str_to(const char *str, unsigned int len, unsigned long &n)
{
	__STR_TO_V(str, len, n = strtoul(str, &pEnd, 0));
}

bool str_to(const char *str, unsigned int len, long long &n)
{
	__STR_TO_V(str, len, n = strtoll(str, &pEnd, 0));
}

bool str_to(const char *str, unsigned int len, unsigned long long &n)
{
	__STR_TO_V(str, len, n = strtoull(str, &pEnd, 0));
}

bool str_to(const char *str, unsigned int len, double &d)
{
	__STR_TO_V(str, len, d = strtod(str, &pEnd));
}

bool str_to(const char *str, unsigned int len, float &f)
{
	__STR_TO_V(str, len, f = strtof(str, &pEnd));
}

bool str_to(const char *str, unsigned int len, long double &d)
{
	__STR_TO_V(str, len, d = strtold(str, &pEnd));
}

}  // namespace mul

#undef __STR_TO_V
