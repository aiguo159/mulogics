/**
@file str_to.hpp

@ingroup mulBase

Wrap stdlib's strtoXX family's functions to return true only if the *whole*
string is converted to the given value type.

*/

#ifndef MUL_STR_STR_TO_H_
#define MUL_STR_STR_TO_H_

#include <string_view>

namespace mul {

bool str_to(const char *str, unsigned int len, long &n);

bool str_to(const char *str, unsigned int len, unsigned long &n);

bool str_to(const char *str, unsigned int len, long long &n);

bool str_to(const char *str, unsigned int len, unsigned long long &n);

bool str_to(const char *str, unsigned int len, double &d);

bool str_to(const char *str, unsigned int len, float &f);

bool str_to(const char *str, unsigned int len, long double &d);

template<typename Data_t>
inline bool str_to(std::string_view s, Data_t &d)
{
	return str_to(s.data(), (unsigned int)s.size(), d);
}
}  // namespace mul

#endif  // MUL_STR_STR_TO_H_
