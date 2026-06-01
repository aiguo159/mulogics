/**
@file cpp_mix.h

@brief Macros definitions to support mix of C & C++ programming.

Use ST_CAST, RE_CAST, CONST_CAST for type casting in C headers that may be
included by both C and C++ source files.

MUL_CASSERT & MUL_CASSERT_G: compile-time assert macros that work in both
C and C++.

@ingroup mulBase
*/

#ifndef MUL_BASE_CPP_MIX_H_
#define MUL_BASE_CPP_MIX_H_

#ifdef __cplusplus

	#define ST_CAST(__type, __v__) (static_cast<__type>(__v__))
	#define RE_CAST(__type, __v__) (reinterpret_cast<__type>(__v__))
	#define CONST_CAST(__type, __v__) (const_cast<__type>(__v__))

	#ifndef CPP_ONLY
		#define CPP_ONLY(...) __VA_ARGS__
	#endif

	#ifndef C_ONLY
		#define C_ONLY(...)
	#endif

#else

	#define ST_CAST(__type, __v__) ((__type)(__v__))
	#define RE_CAST(__type, __v__) ((__type)(__v__))
	#define CONST_CAST(__type, __v__) ((__type)(__v__))

	#ifndef CPP_ONLY
		#define CPP_ONLY(...)
	#endif

	#ifndef C_ONLY
		#define C_ONLY(...) __VA_ARGS__
	#endif

#endif

/// MUL_CASSERT_G, global version of MUL_CASSERT.
#define MUL_CASSERT_G MUL_CASSERT

/// Compile-time assert, asserts that _expr evaluates to true.
/// Use a _token that is indicative of the error.
/// \code
///  MUL_CASSERT(counter>100, COUNTER_MUST_BE_LARGER_THAN_100);
/// \endcode
#if defined(__cplusplus) && (__cplusplus >= 201103L)
	#define MUL_CASSERT(_expr, _token) static_assert(_expr, #_token)
#elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 202311L)
	// C23: static_assert is a keyword
	#define MUL_CASSERT(_expr, _token) static_assert(_expr, #_token)
#elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
	#define MUL_CASSERT(_expr, _token) _Static_assert(_expr, #_token)
#else
	#define MUL_CASSERT(_expr, _token) \
		{ extern int UNUSED_VAR(COMPILE_ASSERT_##_token[(_expr)?1:-1]); }

	#undef MUL_CASSERT_G
	#define MUL_CASSERT_G(_expr, _token) \
		extern int UNUSED_VAR(COMPILE_ASSERT_##_token[(_expr)?1:-1])
#endif

#endif  // MUL_BASE_CPP_MIX_H_
