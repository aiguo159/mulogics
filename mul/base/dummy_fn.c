#include "mul/base/dummy_fn.h"

// *proper* C99 inline
// Use extern line to make compiler emit stand-alone object code for the inline
//   functions.

extern inline void mul_dummy_void(void);

extern inline void mul_dummy_1pvoid(void *UNUSED_ARG(p));

extern inline void mul_dummy_2pvoid(void *UNUSED_ARG(p), void *UNUSED_ARG(p2));

extern inline int mul_dummy_void0(void);

extern inline int mul_dummy_1p0(void *UNUSED_ARG(p));

extern inline int mul_dummy_2p0(void *UNUSED_ARG(p), void *UNUSED_ARG(p2));

/*
void mul_dummy_void(void)
{}

void mul_dummy_1pvoid(void *UNUSED_ARG(p))
{}

void mul_dummy_2pvoid(void *UNUSED_ARG(p), void *UNUSED_ARG(p2))
{}

int mul_dummy_void0(void)
{ return 0; }

int mul_dummy_1p0(void *UNUSED_ARG(p))
{ return 0; }

int mul_dummy_2p0(void *UNUSED_ARG(p), void *UNUSED_ARG(p2))
{ return 0; }
*/
