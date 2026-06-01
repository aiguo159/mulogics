/**
@file dummy_fn.h

@brief Dummy functions.

@ingroup mulBase
*/

#ifndef MUL_BASE_DUMMY_FN_H_
#define MUL_BASE_DUMMY_FN_H_

#include "mul/base/defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
MUL_DUMMY_VOID: A no-op statement that accepts any arguments and does nothing.
Use cases:
  - Suppress "unused parameter" warnings
  - Conditional debug logging that compiles away in release
  - Platform-specific stubs
*/
#define MUL_DUMMY_VOID(...) do{;}while(0)

/*
MUL_DUMMY_INT0: An expression that accepts any arguments, does nothing,
and evaluates to 0.
Use cases:
  - Stub functions that need to return a value (e.g., success code)
  - Conditional checks that compile away
  - Expression context where MUL_DUMMY_VOID won't work
*/
#define MUL_DUMMY_INT0(...) (0)

// *proper* C99 inline

/// A function that takes no argument and does nothing, type of mulVoidFn_t.
/// Consider it something like a no-op that is needed sometimes.
inline void mul_dummy_void(void)
{}

/// A function that does nothing (with an unused pointer argument),
/// type of mul1PtrVoidFn_t.
inline void mul_dummy_1pvoid(void *UNUSED_ARG(p))
{}

inline void mul_dummy_2pvoid(void *UNUSED_ARG(p), void *UNUSED_ARG(p2))
{}

inline int mul_dummy_void0(void)
{ return 0; }

inline int mul_dummy_1p0(void *UNUSED_ARG(p))
{ return 0; }

inline int mul_dummy_2p0(void *UNUSED_ARG(p), void *UNUSED_ARG(p2))
{ return 0; }


/*
/// A function that takes no argument and does nothing, type of mulVoidFn_t.
/// Consider it something like a no-op that is needed sometimes.
void mul_dummy_void(void);

/// A function that does nothing (with an unused pointer argument),
/// type of mul1PtrVoidFn_t.
void mul_dummy_1pvoid(void *UNUSED_ARG(p));

void mul_dummy_2pvoid(void *UNUSED_ARG(p), void *UNUSED_ARG(p2));

int mul_dummy_void0(void);

int mul_dummy_1p0(void *UNUSED_ARG(p));

int mul_dummy_2p0(void *UNUSED_ARG(p0), void *UNUSED_ARG(p2));
*/

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // MUL_BASE_DUMMY_FN_H_
