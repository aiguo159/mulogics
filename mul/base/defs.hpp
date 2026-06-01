/**
@file defs.hpp

@ingroup mulBase

Some basic and commonly useful definitions.

*/

#ifndef MUL_BASE_DEFS_HPP_
#define MUL_BASE_DEFS_HPP_

// Hack to get eclipse to support c++20.
#ifdef __cplusplus
//	#undef __cplusplus
//	#define __cplusplus 202002L
#endif

#include <algorithm>
#include <concepts>
#include <cstdlib>
#include <functional>
#include <memory>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>

#include "mul/base/defs.h"
#include "mul/base/annotations.h"

/// Disable copy and assignment constructors.
#define NO_COPY_ASSIGN(TypeName)  \
	TypeName(const TypeName&) = delete;  \
	TypeName& operator=(const TypeName&) = delete;

/// Disable copy and assignment constructors with templates.
#define NO_COPY_ASSIGN_T(TypeName, ...)  \
	TypeName(const TypeName<__VA_ARGS__>&) = delete;  \
	TypeName& operator=(const TypeName<__VA_ARGS__>&) = delete;

/// Disable copy, assignment, and move constructors.
#define NO_COPY_ASSIGN_MV(TypeName)  \
	NO_COPY_ASSIGN(TypeName)  \
	TypeName(TypeName&&) = delete;  \
	TypeName& operator=(TypeName&&) = delete;

/// Disable copy, assignment, and move constructors with templates.
#define NO_COPY_ASSIGN_MV_T(TypeName, ...)  \
	NO_COPY_ASSIGN_T(TypeName, __VA_ARGS__)  \
	TypeName(TypeName<__VA_ARGS__>&&) = delete;  \
	TypeName& operator=(TypeName<__VA_ARGS__>&&) = delete;

/// Disable move constructor & assignment.
#define NO_MOVE_OPS(TypeName)  \
	TypeName(TypeName&&) = delete;  \
	TypeName& operator=(TypeName&&) = delete;

/// Disable move constructor & assignment with templates.
#define NO_MOVE_OPS_T(TypeName, ...)  \
	TypeName(TypeName<__VA_ARGS__>&&) = delete;  \
	TypeName& operator=(TypeName<__VA_ARGS__>&&) = delete;


#define NOT_COPYABLE : private ::mul::NotCopyable
#define NOT_COPYABLE_N , private ::mul::NotCopyable
#define NOT_MOVEABLE : private ::mul::NotMoveable
#define NOT_MOVEABLE_N , private ::mul::NotMoveable
#define NO_COPYMOVE  : private ::mul::NoCopyMove
#define NO_COPYMOVE_N  , private ::mul::NoCopyMove

/// Casts away const of variable _v.
/// Use this in place of const_cast when type of _v is a derived class of
/// __type, in which case const_cast won't work.
#define RMV_CONST_CAST(__type, __v)  \
const_cast<__type>(static_cast<const __type>(__v))

namespace mul {

// Adapted from boost/asio/detail/noncopyable.hpp {
class NotCopyable {
	NotCopyable(const NotCopyable&) = delete;
	NotCopyable& operator=(const NotCopyable&) = delete;
protected:
	NotCopyable() = default;
	~NotCopyable() = default;
};

class NotMoveable {
	NotMoveable(NotMoveable&&) = delete;
	NotMoveable& operator=(NotMoveable&&) = delete;
protected:
	NotMoveable() = default;
	~NotMoveable() = default;
};

class NoCopyMove {
	NoCopyMove(const NoCopyMove&) = delete;
	NoCopyMove& operator=(const NoCopyMove&) = delete;
	NoCopyMove(NoCopyMove&&) = delete;
	NoCopyMove& operator=(NoCopyMove&&) = delete;
protected:
	NoCopyMove() = default;
	~NoCopyMove() = default;
};
// }

/// Deleter that releases memory with std::free().
struct CFreeDeleter {
	void operator()(void* p) const noexcept {
		if (p) std::free(p);
	}
};

/// Unique pointer for memory that must be released with std::free().
template<typename Val_t = void>
using DeletablePtr = std::unique_ptr<Val_t, CFreeDeleter>;

/// Void specialization of DeletablePtr for untyped allocated memory.
using DeletablePtr_ = DeletablePtr<void>;

// Type aliases. {
/*
using uchar = unsigned char;
using kchar = const char;
using kuchar = const unsigned char;
*/
// }

// Some simple concepts. {

/// Check if the given iterator type is a const iterator.
template<typename It_t>
struct is_const_iterator
{
	inline static const bool value = std::is_const<typename std::remove_pointer<
			typename std::iterator_traits<It_t>::pointer>::type>::value;
};

/// True if the given iterator type is a const iterator.
template<typename It_t>
inline constexpr bool is_const_iterator_v = is_const_iterator<It_t>::value;

/// Requires type T to be a class type.
template<class T>
concept Class_c = std::is_class_v<T>;

/// Requires type T to be convertible to std::string.
template<class T>
concept StringAble_c = std::is_convertible_v<T, std::string>;

/// Requires type T to be convertible to std::string_view.
template<class T>
concept StrViewAble_c = std::is_convertible_v<T, std::string_view>;

/// Requires type T can be "read" as an std::string or std::string_view.
//template<class T> concept ReadAsStr_c = StrViewAble_c<T>;

/// Requires type T to be an enum type.
template<class T>
concept Enum_c = std::is_enum_v<T>;

#if __cplusplus > 202300L
/// Requires type T to be a scoped enum type.
template<class T>
concept EnumCls_c = std::is_scoped_enum_v<T>;
#endif

/// Requires type T to be convertible to an integer (integral or enum type).
template<class T>
concept IntConvertible_c = std::integral<T> || std::is_enum_v<T>;


/// Requires a range to provide array-like random access and size.
template<class Rng_t>
concept ArrLikeRng_c = std::ranges::random_access_range<Rng_t>
		&& std::ranges::sized_range<Rng_t>
		&& requires(const Rng_t &rng, std::ranges::range_size_t<Rng_t> i) {
			{ rng[i] };
		};

/// Concept for index range-checker in array-like structures.
/// Requires a checker object exposing `in_range(idx)` with bool-convertible result,
/// which returns true if the given index is within range, false otherwise.
template <typename RangeChkr, typename Idx_t>
concept ArrIdxRangeChkr_c = requires(RangeChkr &chkr, Idx_t idx) {
	{ chkr.in_range(idx) } -> std::convertible_to<bool>;
};

/// No-op range check, returns true for any index (range check disabled).
template <typename Idx_t, unsigned int cnt>
struct NoopRangeChk {
	static inline constexpr bool in_range(Idx_t) {
		return true;
	}
};

static_assert(mul::ArrIdxRangeChkr_c<mul::NoopRangeChk<int, 4>, int>);

/// Requires type Cls_t to be invokable with no arguments and with return type
/// Result_t.
template <typename Cls_t, typename Result_t>
concept NoArgCallable_c = requires(Cls_t f) {
	{ f() } -> std::same_as<Result_t>;
};

/// Requires type T to be one of the listed types.
template <typename T, typename... U>
concept IsAnyOf_c = (std::same_as<T, U> || ...);

/// A HasOut2OsFn_c class has an "Ostream_t& out2os(Ostream_t&) const" function.
template<class T, class Ostream_t>
concept HasOut2OsFn_c = requires(Ostream_t &os, const T x) {
	// Can't enforce return type since some stream operators may have
	// different return types (rather than the original stream type).
	{ x.out2os(os) };
};

/// Concept for types satisfying the C++ Allocator named requirements.
/// This is the minimal interface required by std::allocator_traits.
///
/// Required:
///   - A::value_type
///   - a.allocate(n) -> A::value_type*
///   - a.deallocate(p, n) -> void
///
/// std::allocator_traits provides defaults for everything else.
template<typename A>
concept Allocator_c = requires(A a, typename A::value_type* p, size_t n) {
	typename A::value_type;
	{ a.allocate(n) } -> std::same_as<typename A::value_type*>;
	{ a.deallocate(p, n) } -> std::same_as<void>;
	// Note: C++ standard says deallocate "shall not throw" but std::allocator
	// is not declared noexcept, so we can't enforce it in the concept.
};

static_assert(Allocator_c<std::allocator<int>>);

/// Interface requirement for an observer of memory allocations
/// (std::allocator like).
template<typename T>
concept AllocObserver_c = requires(
		T x, std::size_t n, std::size_t sz, const T &y) {
	{x.on_allocated(n, sz)};
	{x.on_alloc_fail(n, sz)};
	{x.on_deallocate(n, sz)};
	{x == y} -> std::same_as<bool>;
};

/*template<typename T>
concept AllocObserver_c = requires(T& x, std::size_t n) {
    { x.on_allocated(n) } -> std::same_as<void>;
    { x.on_alloc_fail(n) } -> std::same_as<void>;
    { x.on_dealloc(n) } -> std::same_as<void>;
};*/

/// Dummy allocator observer that doesn't do anything.
/// An observer must implement all interface methods defined in AllocObserver_c.
struct NoopAllocObserver {
	NoopAllocObserver() = default;
	NoopAllocObserver(const NoopAllocObserver &buc) = default;

	constexpr void on_allocated(std::size_t n, std::size_t sz) const noexcept
	{}
	constexpr void on_alloc_fail(std::size_t n, std::size_t sz) const noexcept
	{}
	constexpr void on_deallocate(std::size_t n, std::size_t sz) const noexcept
	{}

	constexpr bool operator == (const NoopAllocObserver &) const noexcept {
		return true;
	}
};

// } concepts


// Some useful trivial classes. {

/// Buffer and its size.
struct SizedBuf {
	char *buf_;
	size_t sz_;
};

/// Void class.
struct Void {};

/// Dummy lock that doesn't actually lock.
struct LOCKABLE NoLock {
	NoLock(const NoLock&) = delete;
	NoLock(NoLock&&) = delete;
	NoLock& operator =(const NoLock&) = delete;
	NoLock& operator =(NoLock&&) = delete;

	constexpr explicit NoLock() noexcept = default;
	inline void lock() noexcept ACQ_LOCK() {}
	inline bool try_lock() noexcept TRY_ACQ_LOCK(true, *this) { return true; }
	inline void unlock() noexcept REL_LOCK() {}

	typedef void* native_handle_type;
	inline native_handle_type native_handle() noexcept { return nullptr; }
};

/// Function object that takes no argument and does nothing.
struct Noop0 {
	/// Result type of function object.
	typedef void result_type;

	/// Does nothing.
	void operator()() const noexcept {}
};

/// Functor that takes a pointer argument and does nothing.
/// Can be used as an empty deleter for std::shared_ptr.
struct Noop {
	/// Result type of function object.
	typedef void result_type;

	/// Does nothing.
	template<typename T>
	void operator()(T*) const noexcept {}
};

/// Output functor that outputs an object to an ouput stream using operator<<.
template<class Ostream_t>
struct ObjOut2Ostream {
	template<class Obj_t>
	Ostream_t &operator()(Ostream_t &os, const Obj_t &obj) const {
		os << obj;
		return os;
	}
};

/// Output functor that intentionally ignores the object and leaves stream
/// unchanged.
template<class Ostream_t>
struct ObjOutNoop {
	template<class Obj_t>
	Ostream_t &operator()(Ostream_t &os, const Obj_t &) const noexcept {
		return os;
	}
};

// } trivial classes


// Useful trivial functions. {

/// Convert an integral or enum value to int.
template<IntConvertible_c Val_t>
inline constexpr int int_(Val_t x) noexcept
{
	return static_cast<int>(x);
}

/// Convert an integral or enum value to unsigned int.
template<IntConvertible_c Val_t>
inline constexpr unsigned int uint_(Val_t x) noexcept
{
	return static_cast<unsigned int>(x);
}

/// Convert an integral or enum value to a specific integer type.
template<typename Int_t, IntConvertible_c Val_t>
inline constexpr Int_t to_int(Val_t x) noexcept
{
	return static_cast<Int_t>(x);
}

/// Casts away const of reference d of a derived class to a reference of
/// a base class.
template<class Base_t, class Derived_t>
inline Base_t &rm_const(const Derived_t &d) noexcept
		requires std::is_base_of_v<Base_t, Derived_t>
{
	return const_cast<Base_t&>(*(static_cast<const Base_t*>(&d)));
}

/// Casts away const of pointer d of a derived class to a pointer of
/// a base class.
template<class Base_t, class Derived_t>
inline Base_t *rm_const(const Derived_t *d) noexcept
		requires std::is_base_of_v<Base_t, Derived_t>
{
	return const_cast<Base_t*>(static_cast<const Base_t*>(d));
}

namespace fn {

/// Explicitly invoke destructor function on the object pointed to by p.
template <class T>
inline void destruct(void *p)
{
	std::destroy_at(static_cast<T*>(p));
}

/// Construct object pointed to by p with given args.
template <class T, class ... Types>
inline void construct(T *p, Types&& ... args)
{
	new (p) T(std::forward<Types>(args)...);
}

/// Explicitly invoke constructor function on the object pointed to by p.
/// @param args: argument(s) to pass to the constructor.
template <class T, class ... Types>
inline void construct(void *p, Types&& ... args)
{
	new (p) T(std::forward<Types>(args)...);
}

/// Standard delete as a function.
template <typename T>
inline void std_del(void *p) {
	delete static_cast<T*>(p);
}

/// Standard delete as a function.
template <typename T>
inline void std_del(T *p) {
	delete p;
}

/// No-op function that accepts arbitrary args.
template<class ... Types>
inline constexpr void noop(Types ... args) noexcept
{}

/// No-op function that accepts a single pointer.
template<typename T>
inline constexpr void noop_tptr(T *) noexcept {}

/// No-op function that accepts a single void* pointer.
inline constexpr void noop_vptr(void *) noexcept {}

/// Return true if x is an even integer number.
inline constexpr bool is_even(std::integral auto x) noexcept
{
	return (x & 1) == 0;
}

/// Return true if integer x is a power of 2.
inline constexpr bool is_power2(std::integral auto x) noexcept
{
	return (x & (x - 1)) == 0;
}

}  // namespace fn

// } trivial functions

// More syntactic sugars

/// Returns the length of a string literal, excluding the null terminator.
template <size_t N>
constexpr size_t str_literal_len(const char (&str)[N]) {
	return N - 1;  // Subtract 1 for the null terminator.
}

/// Returns a string_view over a string literal, excluding the null terminator.
template <size_t N>
constexpr std::string_view str_v(const char (&str)[N]) {
	return std::string_view{str, N - 1};
}


/// Functor that constructs an object in caller-provided storage.
struct Construct {
	template <class T, class ... Types>
	constexpr void operator()(T* p, Types&& ... args) const {
		new (p) T(std::forward<Types>(args)...);
	}
};

/// Functor that deletes an object with standard delete.
struct StdDel {
	template <typename T>
	constexpr void operator()(T* p) const {
		delete p;
	}
};

/// Compile-time wrapper for a string literal, preserving its full array size.
template<size_t N>
struct StrLiteral {
	char str_[N];

	constexpr StrLiteral(const char (&str)[N]) {
		std::copy_n(str, N, str_);
	}

	inline constexpr const char *c_str() const noexcept { return &str_[0]; }
	inline constexpr size_t size() const noexcept { return N; }
};

template<>
struct StrLiteral<0> {
	constexpr StrLiteral() = default;

	inline constexpr const char *c_str() const { return ""; }
	inline constexpr size_t size() const { return 0; }
};

/// Mix one or multiple simple/trivial types (with no-argument constructors)
/// with an existing type to create a composite type.
/// 0-cost abstraction.
/// @tparam T: the main type, which we want to "mix-in" additional
/// 	capabilities/"features" provided via Types....
/// @tparam Types: other types to mix with T.
template <class T, class ... Types> requires std::is_class_v<T>
struct MixIn : public T, public Types ...
{
	// Inherit all constructors from T.
	using T::T;
};

}  // namespace mul

/// Define operator << for all HasOut2OsFn_c classes.
template<class Ostream_t, mul::HasOut2OsFn_c<Ostream_t> T>
inline Ostream_t& operator << (Ostream_t& os, const T &x)
{
	x.out2os(os);
	return os;
}

#define _MUL_GEN_XTPL_FN(fn_act)  \
template<class ... Types>  \
void fn_act(Types&& ... args)  \
{  \
	A1Cls::fn_act(std::forward<Types>(args)...);  \
	A2Cls::fn_act(std::forward<Types>(args)...);  \
}

#define MUL_DEF_DUAL_ACTOR(ActorName, ...)  \
template<class A1Cls, class A2Cls>  \
struct ActorName : public A1Cls, public A2Cls {  \
	template<class ... Types>  \
	ActorName(Types&& ... args) : A1Cls{std::forward<Types>(args)...},  \
			A2Cls{std::forward<Types>(args)...}  \
	{}  \
	MUL_FOR_EACH(_MUL_GEN_XTPL_FN, __VA_ARGS__)  \
};


#endif  // MUL_BASE_DEFS_HPP_
