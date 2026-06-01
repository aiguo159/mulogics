/**
@file type_list.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE_TYPE_LIST_HPP_
#define MUL_BASE_TYPE_LIST_HPP_

#include <cstdint>

#include "mul/base/defs.hpp"

namespace mul {

/**
A "type list" is a class that contains an (ordered & indexed) list of types.
It provides the following:
- an enum (class) named TypeId that defines 0-based index for all types.
- a const(expr) number TYPE_CNT that is the number of types.
- type trait TypeMap<TypeId>(via ::type) that provides types for all type-id.

At the end of the class definitions, use macro
MUL_DCL_TYPELIST_STATICS(TypeListName)
to define all static class members that are used by classes such as DynaPack.
Have MUL_DCL_TYPELIST_STATICS at the end of class definition because
it will declare everything as public.
In the C++ file, use macro MUL_DEF_TYPELIST_STATICS to define the static
variables declared by MUL_DCL_TYPELIST_STATICS -- make sure it is enclosed
inside the proper namespace if the "type list" is defined within one.

Static members created by the MUL_DCL_TYPELIST_STATICS macro are:
- type trait Id2Type<TypeId>.
- unsigned int _arTypeSizes[TYPE_CNT]: an array of type sizes for each of
  the types.
- std::function<void(void *p)> _arDeleteFns[TYPE_CNT]: an array of "delete"
  functions for each of the types.
- std::function<void(void *p)> _arDestructFns[TYPE_CNT]: an array of
  "destructor" functions for each of the types. Note that a "delete" function
  works like a regular C++ delete that releases memory, while a "destructor"
  function calls placement "destructor" that doesn't release memory.
- template<TypeId id, class ... Types> void construct(void *p, Types ... args):
  does placement new.
- template<TypeId eid> void destruct(void *p): placement destruct.
- void destruct(unsigned int i, void *p): placement destruct.
*/

namespace _type_list {

// Helper template that sets-up the static members of a "type list". {
template <class TypeList_t, unsigned int idx>
struct _TypeListStaticsSetter {

	constexpr _TypeListStaticsSetter() {}

	constexpr unsigned int _setup_statics() {
		if (idx > 0) {
			if (idx < TypeList_t::TYPE_CNT) {
				constexpr auto eid = typename TypeList_t::TypeId(idx);
				TypeList_t::_arDestructFns[idx] = mul::fn::destruct<
						typename TypeList_t::template Id2Type<eid>>;
				TypeList_t::_arDeleteFns[idx] = [](void *p) {
					delete static_cast<
							typename TypeList_t::template Id2Type<eid>*>(p);
				};
				TypeList_t::_arTypeSizes[idx] =
						sizeof(typename TypeList_t::template Id2Type<eid>);
			}
			_TypeListStaticsSetter<TypeList_t, idx - 1> d2;
			if (idx < TypeList_t::TYPE_CNT) {
				return 1 + d2._setup_statics();
			} else {
				return d2._setup_statics();
			}
		} else {
			return 0;
		}
	}
};

template <class TypeList_t>
struct _TypeListStaticsSetter<TypeList_t, 0> {
	constexpr _TypeListStaticsSetter() {}
	constexpr unsigned int _setup_statics() {
		constexpr auto eid = typename TypeList_t::TypeId(0);
		TypeList_t::_arDestructFns[0] =
				mul::fn::destruct<typename TypeList_t::template Id2Type<eid>>;
		TypeList_t::_arDeleteFns[0] = [](void *p) {
			delete static_cast<typename TypeList_t::template Id2Type<eid>*>(p);
		};
		TypeList_t::_arTypeSizes[0] =
				sizeof(typename TypeList_t::template Id2Type<eid>);
		return 1;
	}
};

template <class TypeList_t>
constexpr unsigned int _setup_typelist_statics()
{
	_TypeListStaticsSetter<TypeList_t, TypeList_t::TYPE_CNT - 1> dc;
	return dc._setup_statics();
}
// }

// Helper template that calculates memory required to pack all elements
// in a consecutive memory block. Elements are selected from the list
// via a list of bool flags as template arguments.
// {

template <class TypeList_t, unsigned int start>
constexpr unsigned int _calculate_bytes_req() {
	return 0;
}

template <class TypeList_t, unsigned int start, bool first, bool ...flags>
constexpr unsigned int _calculate_bytes_req() {
	if (start < TypeList_t::TYPE_CNT) {
		constexpr auto eid = typename TypeList_t::TypeId(start);
		unsigned int sz = first ?
				sizeof(typename TypeList_t::template Id2Type<eid>) : 0;
		return sz + _calculate_bytes_req<TypeList_t, start + 1, flags...>();
	}
	return 0;
}
// }

// Helper template that calculates offset for all elements when they are packed
// in a consecutive memory block. Elements are selected from the list
// via a list of bool flags as template arguments.
// {

template <class TypeList_t, typename Offset_t, unsigned int start>
constexpr unsigned int _calculate_offset(
		unsigned int last_offset, Offset_t *arOffset) {
	return 0;
}

template <class TypeList_t, typename Offset_t, unsigned int start,
		bool first, bool ...flags>
constexpr unsigned int _calculate_offset(
		Offset_t last_offset, Offset_t *arOffset) {
	if (start < TypeList_t::TYPE_CNT) {
		constexpr auto eid = typename TypeList_t::TypeId(start);
		unsigned int sz;
		unsigned int tot = last_offset;
		if (first) {
			sz = sizeof(typename TypeList_t::template Id2Type<eid>);
			arOffset[start] = last_offset;
			tot += sz;
		} else {
			sz = 0;
			arOffset[start] = 0;
		}
		return sz + _calculate_offset<TypeList_t, Offset_t, start + 1, flags...>
				(tot, arOffset);
	}
	return 0;
}

// }

}  // namespace _type_list

template <class TypeList_t, bool ...flags>
constexpr unsigned int types_bytes_req() {
	return _type_list::_calculate_bytes_req<TypeList_t, 0, flags...>();
}

}  // namespace mul

// _arDeleteFns: functions to delete objects including releasing memory.
// _arDestructFns: functions to "destruct" objects without releasing memory.
#define MUL_DCL_TYPELIST_STATICS(_ClsName)  \
public:  \
template<TypeId id>  \
using Id2Type = typename TypeMap<id>::type;  \
static unsigned int _arTypeSizes[TYPE_CNT];  \
static std::function<void(void *p)> _arDeleteFns[TYPE_CNT];  \
static std::function<void(void *p)> _arDestructFns[TYPE_CNT];  \
static unsigned int _dummyCounter;  \
template<TypeId id, class ... Types>  \
static void construct(void *p, Types ... args) {  \
	::mul::fn::construct<typename TypeMap<id>::type>(p, args...);  \
}  \
template<TypeId eid>  \
static void del_by_eid(void *p) {  \
	delete static_cast<Id2Type<eid> *>(p);  \
}  \
template<TypeId eid>  \
static void destruct(void *p) {  \
	::mul::fn::destruct<typename _ClsName::Id2Type<eid>>(p);  \
}  \
static void destruct(unsigned int i, void *p) {  \
	_arDestructFns[i](p);  \
}  \
static inline unsigned int type_size(unsigned int ix) {  \
	return ix < TYPE_CNT ? _arTypeSizes[ix] : 0;  \
}  \
template<TypeId eid>  \
static inline unsigned int type_size() {  \
	return _arTypeSizes[(unsigned int)(eid)];  \
}

#define MUL_DEF_TYPELIST_STATICS(_ClsName)  \
unsigned int _ClsName::_arTypeSizes[TYPE_CNT]{0};  \
std::function<void(void *p)> _ClsName::_arDeleteFns[TYPE_CNT]  \
		{::mul::fn::noop_vptr};  \
std::function<void(void *p)> _ClsName::_arDestructFns[TYPE_CNT]  \
		{::mul::fn::noop_vptr};  \
unsigned int _ClsName::_dummyCounter =  \
		::mul::_type_list::_setup_typelist_statics<_ClsName>();

#define MUL_MK_TYPELIST(_ClsName, _TypeCnt, _TypeIDs...)  \
static constexpr const int TYPE_CNT = _TypeCnt;  \
enum class TypeId { _TypeIDs };  \
template<TypeId id>  \
struct TypeMap { typedef void type; };  \
MUL_DCL_TYPELIST_STATICS(_ClsName)

#define MUL_DEF_TYPELIST_TYPE(_ClsName, _Id, _Type)  \
template<>  \
struct _ClsName::TypeMap<_ClsName::TypeId::_Id> {  \
	typedef _Type type; \
};

#define MUL_DEF_TYPELIST(_ClsName, _TypeCnt, _TypeIDs...)  \
struct _ClsName { MUL_MK_TYPELIST(_ClsName, _TypeCnt, _TypeIDs); };

#define MUL_TPLIST_TYPE(_ClsName, _Id)  \
		_ClsName::TypeMap<_ClsName::TypeId::_Id>::type
#endif  // MUL_BASE_TYPE_LIST_HPP_
