/**
@file fn_types.h

@brief Common basic function type definitions to support mul programming style.

@ingroup mulBase
*/

#ifndef MUL_BASE_FN_TYPES_H_
#define MUL_BASE_FN_TYPES_H_

#include <stdbool.h>

#include "mul/base/defs.h"

/// Return code from a lock/try-lock function indicating lock is obtained.
enum { eMulLockOK = 0 };

// All function types are "function types", i.e., not function pointers.
// To declare a function pointer of a given type, use e.g.:
//   mulThrdIdFn_t* pFnGetThrdId;

/// Type of function to get normalized thread ID [0 ... max-1].
typedef unsigned int(mulThrdIdFn_t)(void);

/// Type of exclusive lock init function
typedef int(mulLockInitFn_t)(void*, const void*);

/// Type of function for operations on a lock: lock, unlock, try-lock,
/// shared-lock, destroy-lock. All these functions share the same signature.
typedef int(mulLockOpFn_t)(void*);

/// Type of function that takes no argument and has no return.
typedef void(mulVoidFn_t)(void);

/// Type of function that takes one data pointer and has no return.
typedef void(mul1PtrVoidFn_t)(void*);

/// Type of function that takes 2 data pointers and has no return.
typedef void(mul2PtrVoidFn_t)(void*, void*);

/// Type of function that takes no argument and returns int.
typedef int(mulVoidToIntFn_t)(void);

/// Type of function that takes one data pointer and returns int.
typedef int(mul1PtrToIntFn_t)(void*);

/// Type of function that takes 2 data pointers and returns int.
typedef int(mul2PtrToIntFn_t)(void*, void*);

typedef enum {
	eMulCmpLT = -1,
	eMulCmpEQ = 0,
	eMulCmpGT = 1,
	eMulCmpNE = 2
} mulCmpCode_t;

/// Comparison function that takes 2 pointer arguments, and returns int.
///@return one of the values defined in mulCmpCode_t.
typedef mulCmpCode_t(mulCmpFn_t)(const void* pKey1, const void* pKey2);

typedef bool(mulPredicateFn_t)(const void* x);

typedef bool(mulP2PredicateFn_t)(const void* p, const void* x);

#endif // MUL_BASE_FN_TYPES_H_
