/**
@file shorty.h

@brief Convenient shorthand macros.

@ingroup mulBase
*/

#ifndef MUL_BASE_SHORTY_H_
#define MUL_BASE_SHORTY_H_

#define DO_IF(condition, ...)  \
if (condition) { __VA_ARGS__; }

/// Run code with the protection of pthread_mutex_t __mtx.
#define WITH_PTHREAD_MTX(__mtx, ...) \
do { pthread_mutex_lock(__mtx);  \
__VA_ARGS__;  \
pthread_mutex_unlock(__mtx); } while (0)

/// Run code with the protection of pthread_spinlock_t __spin.
#define WITH_PTHREAD_SPIN(__spin, ...) \
do { pthread_spin_lock(__spin);  \
__VA_ARGS__;  \
pthread_spin_unlock(__spin); } while (0)

// In all macros, "__expression" will be evaluated once; "__val" should be a
// constant or const __expression that will NOT cause side effect when evaluated
// multiple times.
// STOP: return without any value; for use in function with void return;
// RTN: return a certain value.

/// Stops & returns if __expression evaluated to be false.
#define STOP_IF_FALSE(__expression) if (!(__expression)) { return; }

/// Stops & returns if __expression evaluated to be a NULL pointer.
#define STOP_IF_NULL(__expression) if ((__expression) == NULL) { return; }

/// Stops & returns if __expression evaluated to be equal to __val.
#define STOP_IF_EQ(__val, __expression)  \
if ((__val) == (__expression)) { return; }

/// Stops & returns if __expression is NOT equal to __val.
#define STOP_IF_NOT_EQ(__val, __expression)  \
if ((__val) != (__expression)) { return; }

/// Stops & returns if __expression (e.g., function call) is evaluated to be
///   error (<0 int).
#define STOP_IF_ERR(__expression)  \
if (0 > (__expression)) { return; }

/// Returns the given return value __val if __expression evaluated to be false.
#define RTN_IF_FALSE(__expression, __val) if (!(__expression)) { return __val; }

/// Returns the given return value __val if __expression is a null pointer.
#define RTN_IF_NULL(__expression, __val)  \
if ((__expression) == NULL) { return __val; }

/// Returns the value of __expression if it is evaluated to be equal to __val.
#define RTN_IF_EQ(__val, __expression)  \
if ((__val) == (__expression)) { return (__val); }

/// Returns __x if the value of __expression is evaluated to be equal to __val.
#define RTN_X_IF_EQ(__val, __expression, __x)  \
if ((__val) == (__expression)) { return __x; }

/// Returns __x if the value of __expression is NOT equal to __val.
#define RTN_X_IF_NOT_EQ(__val, __expression, __x)  \
if ((__val) != (__expression)) { return __x; }

/// Returns the error code if function call returns error (<0 int).
#define RTN_IF_ERR(__fn_call)  \
do { int rtn = __fn_call; if (0 > rtn) { return rtn; } } while(0)

#endif  // MUL_BASE_SHORTY_H_
