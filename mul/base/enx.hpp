/**
@file enx.hpp

@brief Enhanced enum helpers and macro utilities.

Provides:
- `i2en`, `enx_has`, `en_opt` for integer↔enum conversion/validation.
- Enum declaration helpers with `to_cstr`/`to_str_v` generation.
- Enum validation helper generation (`MUL_DEF_EN_HAS_FN`).
- Optional enum bitwise operators (`MUL_DEF_EN_BITOPS`).
- Optional enum/integer comparison operators (`MUL_DEF_EN_INT_CMP_OPS`).

@ingroup mulBase

*/

#ifndef MUL_BASE_ENX_HPP_
#define MUL_BASE_ENX_HPP_

#include <concepts>
#include <optional>
#include <string_view>
//#include <type_traits>

#include "mul/base/defs.hpp"

namespace mul {

namespace kcs {
inline constexpr const GLOBAL_INV char g_psEnUndef[] = "en_undefined";
}

/// Convert an integer to an enumerator of the given type.
template<Enum_c En_t, std::integral Int_t=unsigned int>
inline constexpr En_t i2en(Int_t i) noexcept
{
	return static_cast<En_t>(i);
}

/// Test if the enumerator of type EnType converted from the given int
/// is defined or not.
/// There must be a specialized enx_has() function for EnType defined.
template<class EnType, std::integral Int_t=unsigned int>
inline constexpr bool enx_has(Int_t i) noexcept
{
	return enx_has(static_cast<EnType>(i));
}

/// Convert an integer to a std::optional of an enumerator of the given type.
template<Enum_c En_t, std::integral Int_t=unsigned int>
inline constexpr std::optional<En_t> en_opt(Int_t i) noexcept
{
	if (enx_has<En_t>(i)) {
		return static_cast<En_t>(i);
	}
	return {};
}

}  // namespace mul

/// Define a to_cstr(EnType en) function for the given enum type EnType.
/// @param EnType: type of the enum.
/// @param nameAttr: a (static or global) array of C strings to used as names
///   for each enum.
/// @param cnt: size of the nameArr.
/// @param undefName: C-string to return if the enum passed to the function
///   is out of range.
#define MUL_DEF_EN_CSTR_FN_X(EnType, nameArr, cnt, undefName)  \
inline constexpr const char *to_cstr(EnType _e) noexcept  \
{  \
	auto i = ::mul::uint_(_e);  \
	if (i < cnt) { return nameArr[i]; }  \
	return undefName;  \
}

/// Define a to_cstr(EnType en) function for the given enum type EnType,
/// use mul::k::g_psEnUndef for enum out of range.
/// @see DEF_EN_TO_CSTR_FN_X().
#define MUL_DEF_EN_CSTR_FN(EnType, nameArr, cnt)  \
MUL_DEF_EN_CSTR_FN_X(EnType, nameArr, cnt, ::mul::kcs::g_psEnUndef)


/* One can do like this:
template<class En_t>
const auto int_ = to_int<int, En_t>;

template<class En_t>
const auto uint_ = to_int<unsigned int, En_t>;

But will need to specify template type invoking int_ or uint_; unlike the
explicitly defined int_ & uint_, template type can be deduced by the complier.
g++ 11.3.

*/

// From https://www.scs.stanford.edu/~dm/blog/va-opt.html {

#define _MUL_ENUM_CASE_TO_CSTR(name) case name: return #name;

#define _MUL_ENUM_CASE_TO_STR_V(name)  \
		case name: return ::mul::str_v(#name);


/// Similar to boost reflection for enum:
/// https://www.boost.org/doc/libs/1_87_0/libs/describe/doc/html/describe.html#enums
#define MUL_DEF_ENUM_TO_CSTR(EnType, ...)  \
constexpr const char *to_cstr(EnType _e)  \
{  \
	using enum EnType;  \
	switch (_e) {  \
		MUL_FOR_EACH(_MUL_ENUM_CASE_TO_CSTR, __VA_ARGS__)  \
	default: ;  \
	}  \
	return ::mul::kcs::g_psEnUndef;  \
}

#define MUL_DEF_ENUM_TO_STR_V(EnType, ...)  \
constexpr std::string_view to_str_v(EnType _e)  \
{  \
	using enum EnType;  \
	switch (_e) {  \
		MUL_FOR_EACH(_MUL_ENUM_CASE_TO_STR_V, __VA_ARGS__)  \
	default: ;  \
	}  \
	return std::string_view{  \
		::mul::kcs::g_psEnUndef,  \
		::mul::str_literal_len(::mul::kcs::g_psEnUndef)};  \
}

/// Define an enum type along with to_cstr() and to_str_v() functions;
/// will use the enumerator as the name in the to_cstr() function.
/// Restriction: enumerator(s) listed can't have value (e.g., ENA=3).
#define MUL_DEF_NAMED_ENUM(EnType, ...)  \
enum EnType { __VA_ARGS__ };  \
MUL_DEF_ENUM_TO_CSTR(EnType,  __VA_ARGS__)  \
MUL_DEF_ENUM_TO_STR_V(EnType,  __VA_ARGS__)

/// Define an enum class type along with to_cstr() and to_str_v() functions;
/// will use the enumerator as the name in the to_cstr() function.
/// Restriction: enumerator(s) listed can't have value (e.g., ENA=3).
#define MUL_DEF_NAMED_EN_CLS(EnType, ...)  \
enum class EnType { __VA_ARGS__ };  \
MUL_DEF_ENUM_TO_CSTR(EnType, __VA_ARGS__)  \
MUL_DEF_ENUM_TO_STR_V(EnType,  __VA_ARGS__)

/// Define an enum class type along with a to_str_v() function.
#define MUL_DEF_EN_CLS_STR_V(EnType, ...)  \
enum class EnType { __VA_ARGS__ };  \
MUL_DEF_ENUM_TO_STR_V(EnType, __VA_ARGS__)

// }

#define _MUL_ENUM_HAS_CASE(name) case name: return true;

/// Define an enx_has() function for the given enum class type EnType.
#define MUL_DEF_EN_HAS_FN(EnType, ...)  \
constexpr bool enx_has(EnType _e)  \
{  \
	using enum EnType;  \
	switch (_e) {  \
		MUL_FOR_EACH(_MUL_ENUM_HAS_CASE, __VA_ARGS__)  \
	default: ;  \
	}  \
	return false;  \
}

/// Define an enum type type along with a to_cstr() function and an enx_has()
/// function.
/// @see MUL_DEF_NAMED_ENUM
#define MUL_DEF_ENX_ENUM(EnType, ...)  \
MUL_DEF_NAMED_ENUM(EnType, __VA_ARGS__)  \
MUL_DEF_EN_HAS_FN(EnType, __VA_ARGS__)

/// Define an enum class type along with a to_cstr() function and an enx_has()
/// function.
/// @see MUL_DEF_ENX_ENUM
#define MUL_DEF_ENX_EN_CLS(EnType, ...)  \
MUL_DEF_NAMED_EN_CLS(EnType, __VA_ARGS__)  \
MUL_DEF_EN_HAS_FN(EnType, __VA_ARGS__)

/// Define bitwise (flag) operators for the given enum type EnType, with
/// result in integer type FlagType.
/// EnType values will be converted to FlagType (of an integer type) to do the
/// bitwise operations; result will be of FlagType and is not converted back to
/// EnType -- technically the result may not be a valid EnType value.
/// This value type behavior is different from DEFINE_ENUM_FLAG_OPERATORS
/// in winnt.h of Windows. I believe the choice here is more sensible.
#define MUL_DEF_EN_BITOPS(EnType, FlagType)  \
inline constexpr FlagType operator | (EnType x, EnType y)  \
{ return  static_cast<FlagType>(x) | static_cast<FlagType>(y); }  \
inline constexpr FlagType operator | (EnType x, FlagType y)  \
{ return  static_cast<FlagType>(x) | y; }  \
inline constexpr FlagType operator | (FlagType x, EnType y)  \
{ return x | static_cast<FlagType>(y); }  \
inline constexpr FlagType operator |= (FlagType &x, EnType y)  \
{ return (x |= static_cast<FlagType>(y)); }  \
inline constexpr FlagType operator & (EnType x, EnType y)  \
{ return  static_cast<FlagType>(x) & static_cast<FlagType>(y); }  \
inline constexpr FlagType operator & (EnType x, FlagType y)  \
{ return  static_cast<FlagType>(x) & y; }  \
inline constexpr FlagType operator & (FlagType x, EnType y)  \
{ return x & static_cast<FlagType>(y); }  \
inline constexpr FlagType operator &= (FlagType &x, EnType y)  \
{ return (x &= static_cast<FlagType>(y)); }  \
inline constexpr FlagType operator ^ (EnType x, EnType y)  \
{ return  static_cast<FlagType>(x) ^ static_cast<FlagType>(y); }  \
inline constexpr FlagType operator ^ (EnType x, FlagType y)  \
{ return  static_cast<FlagType>(x) ^ y; }  \
inline constexpr FlagType operator ^ (FlagType x, EnType y)  \
{ return  static_cast<FlagType>(y) ^ x; }  \
inline constexpr FlagType operator ^= (FlagType &x, EnType y)  \
{ return (x ^= static_cast<FlagType>(y)); }  \
inline constexpr FlagType operator ~ (EnType x)  \
{ return ~(static_cast<FlagType>(x)); }

/// Define bitwise (flag) operators for the given enum type EnType, with
/// result type of unsigned int.
#define MUL_DEF_EN_BITOPS_(EnType) MUL_DEF_EN_BITOPS(EnType, unsigned int)

#define MUL_DEF_EN_INT_CMP_OPS(EnType)  \
inline bool operator == (EnType x, std::integral auto y)  \
{ return static_cast<decltype(y)>(x) == y; }  \
inline bool operator != (EnType x, std::integral auto y)  \
{ return static_cast<decltype(y)>(x) != y; }  \
inline bool operator < (EnType x, std::integral auto y)  \
{ return static_cast<decltype(y)>(x) < y; }  \
inline bool operator > (EnType x, std::integral auto y)  \
{ return static_cast<decltype(y)>(x) > y; }  \
inline bool operator <= (EnType x, std::integral auto y)  \
{ return static_cast<decltype(y)>(x) <= y; }  \
inline bool operator >= (EnType x, std::integral auto y)  \
{ return static_cast<decltype(y)>(x) >= y; }  \
inline bool operator == (std::integral auto x, EnType y)  \
{ return x == static_cast<decltype(x)>(y); }  \
inline bool operator != (std::integral auto x, EnType y)  \
{ return x != static_cast<decltype(x)>(y); }  \
inline bool operator < (std::integral auto x, EnType y)  \
{ return x < static_cast<decltype(x)>(y); }  \
inline std::strong_ordering operator <=> (EnType x, std::integral auto y) {  \
auto v = static_cast<decltype(y)>(x);  \
if (v == y) { return std::strong_ordering::equal;}  \
if (v < y) { return std::strong_ordering::less;}  \
return std::strong_ordering::greater; }  \
inline std::strong_ordering operator <=> (std::integral auto x, EnType y) {  \
auto v = static_cast<decltype(x)>(y);  \
if (x == v) { return std::strong_ordering::equal;}  \
if (x < v) { return std::strong_ordering::less;}  \
return std::strong_ordering::greater; }

#endif  // MUL_BASE_ENX_HPP_
