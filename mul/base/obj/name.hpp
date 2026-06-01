/**
@file name.hpp

Object naming interfaces and concepts.

@ingroup mulBase

*/

#ifndef MUL_BASE_OBJ_NAME_HPP_
#define MUL_BASE_OBJ_NAME_HPP_

#include <concepts>
#include <ostream>
#include <string>
#include <string_view>

namespace mul {

template<class T>
concept HasUname_c = requires(T x, std::ostream &os) {
	requires std::same_as<decltype(x.uname()), std::string>
			|| std::same_as<decltype(x.uname()), std::string_view>;

	// Can't enforce return type since some stream operators may have
	// different return types (rather than the original stream type).
	{ x.out2os(os) };
};


template<class T>
concept HasCname_c = requires(T x) {
	{ x.cname() } -> std::same_as<const char *>;
};

namespace kcs {
inline constexpr const char *emptyNts = "";
inline constexpr std::string_view emptyStr{""};
}

struct EmptyCname {
	const char *cname() const noexcept {
		return kcs::emptyNts;
	}
};

struct EmptyUname {
	std::string_view uname() const noexcept {
		return kcs::emptyStr;
	}

	inline std::ostream &out2os (std::ostream &os) const noexcept {
		return os;
	}
};


/// Interface of class that provides a C-style null-terminated string name.
struct CstrName {
	virtual const char *cname() const = 0;

protected:
	~CstrName() = default;
};

struct DvEmptyCname : public CstrName {
	const char *cname() const noexcept final {
		return kcs::emptyNts;
	}

	virtual ~DvEmptyCname() = default;
};

}  // namespace mul

#endif  // MUL_BASE_OBJ_NAME_HPP_
