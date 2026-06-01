/**

@file atomic_types.h

@brief Atomic types that work for both C & C++.

Unfortunately <stdatomic.h> doesn't work in C++ (g++).
To support mix of C/C++ programming, include this header and use types
defined here in C header files that may be included in cpp files.

https://gcc.gnu.org/bugzilla/show_bug.cgi?id=60932

http://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0124r5.html

https://lwn.net/Articles/586838/
https://lwn.net/Articles/691128/


@todo add more types as needed.
@todo add load/store operations as they may be used in static inlines in headers.

@todo ? memory barriers?

@ingroup mulBase
*/

#ifndef MUL_BASE_ATOMIC_TYPES_H_
#define MUL_BASE_ATOMIC_TYPES_H_

#include "mul/base/usp_only.h"

#ifdef __cplusplus

#include <atomic>

using atomic_int_t = std::atomic_int;
using atomic_uint_t = std::atomic_uint;
using atomic_int32_t = std::atomic_int32_t;
using atomic_int64_t = std::atomic_int64_t;
using atomic_uint32_t = std::atomic_uint32_t;
using atomic_uint64_t = std::atomic_uint64_t;

// Fast types
using atomic_int_fast32_t = std::atomic_int_fast32_t;
using atomic_int_fast64_t = std::atomic_int_fast64_t;
using atomic_uint_fast32_t = std::atomic_uint_fast32_t;
using atomic_uint_fast64_t = std::atomic_uint_fast64_t;

using atomic_flag_t = std::atomic_flag;
using atomic_bool_t = std::atomic_bool;

#define DEF_ATOMIC_TYPE(__baseType, __derivedAtomicType)  \
typedef std::atomic<__baseType> __derivedAtomicType

#define DEF_ATOMIC_VAR(__baseType, __varName)  \
std::atomic<__baseType> __varName

#define ATOMIC_FLAG_CLR(__ptr2Flag)  \
	(__ptr2Flag)->clear()

#define ATOMIC_FLAG_TEST_N_SET(__ptr2Flag)  \
	(__ptr2Flag)->test_and_set()

#else

#include <stdatomic.h>
#include <stdint.h>

typedef atomic_int atomic_int_t;
typedef atomic_uint atomic_uint_t;

typedef _Atomic int32_t atomic_int32_t;
typedef _Atomic int64_t atomic_int64_t;
typedef _Atomic uint32_t atomic_uint32_t;
typedef _Atomic uint64_t atomic_uint64_t;

// Fast types are standard:  atomic_int_fast32_t, atomic_int_fast64_t,
// atomic_uint_fast32_t, atomic_uint_fast64_t

typedef atomic_flag atomic_flag_t;
typedef atomic_bool atomic_bool_t;

#define DEF_ATOMIC_TYPE(__baseType, __derivedAtomicType)  \
typedef _Atomic __baseType __derivedAtomicType

#define DEF_ATOMIC_VAR(__baseType, __varName)  \
_Atomic __baseType __varName

#define ATOMIC_FLAG_CLR(__ptr2Flag)  \
	atomic_flag_clear(__ptr2Flag)

#define ATOMIC_FLAG_TEST_N_SET(__ptr2Flag)  \
	atomic_flag_test_and_set(__ptr2Flag)

#endif  // __cplusplus


#endif  // MUL_BASE_ATOMIC_TYPES_H_
