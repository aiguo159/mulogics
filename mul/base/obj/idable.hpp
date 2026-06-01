/**
@file idable.hpp

Object id interfaces and concepts.

@ingroup mulBase

*/

#ifndef MUL_BASE_OBJ_IDABLE_HPP_
#define MUL_BASE_OBJ_IDABLE_HPP_

#include <concepts>

namespace mul {

/// Interface providing a function to return a unique id (uid).
template<typename Id_t=unsigned>
struct Uid {
	virtual Id_t uid() const noexcept = 0;

	virtual ~Uid() = default;

	using uid_t = Id_t;
};

/// Interface providing 2 functions to id objects: one to return a C-style
/// string of class(ifier) name, one to return a unique id (uid) (inherited
/// from HasUid).
template<typename Id_t=unsigned>
struct Idable : public Uid<Id_t> {
	virtual const char *cls_name() const noexcept = 0;

	virtual ~Idable() = default;
};

template<class T>
concept HasUid_c = requires(T x) {
	typename T::uid_t;
	requires std::same_as<decltype(x.uid()), typename T::uid_t>
			|| std::same_as<decltype(x.uid()), const typename T::uid_t>
			|| std::same_as<decltype(x.uid()), const typename T::uid_t&>;
};

}  // namespace mul

#endif  // MUL_BASE_OBJ_IDABLE_HPP_
