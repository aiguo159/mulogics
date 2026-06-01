/**
@file vc_warn.h

@brief Convenient macros suppress annoying Microsoft Visual C/C++ warnings.

@ingroup mulBase
*/

#ifndef MUL_BASE_VC_WARN_H_
#define MUL_BASE_VC_WARN_H_

// Default we allow disabling of VC warnings.
// Define MUL_NO_DISABLE_VC_WARNS to disallow VC warning disabling.
#if defined(_MSC_VER) && !defined(MUL_NO_DISABLE_VC_WARNS)

	#define VC_WARN_DISABLE(warnNum) __pragma(warning(disable : warnNum))

	#define VC_WARN_PUSH_DISABLE(warnNum)  \
		__pragma(warning(push)) __pragma(warning(disable : warnNum))

	#define VC_WARN_POP __pragma(warning(pop))

#else
	#define VC_WARN_DISABLE(warnNum)
	#define VC_WARN_PUSH_DISABLE(warnNum)
	#define VC_WARN_POP
#endif

// warning C4100: 'identifier' : unreferenced formal parameter
//   The formal parameter is not referenced in the body of the function.
//   The unreferenced parameter is ignored.
// C4100 can also be issued when code calls a destructor on an otherwise
//   unreferenced parameter of primitive type. This is a limitation of the
//   Microsoft C++ compiler.
#define VC_WARN_NO_4100 VC_WARN_DISABLE(4100)

// warning C4127: conditional expression is constant
#define VC_WARN_NO_4127 VC_WARN_DISABLE(4127)

// C4514: 'function' : unreferenced inline function has been removed
#define VC_WARN_NO_4514 VC_WARN_DISABLE(4514)

// warning C4200: nonstandard extension used : zero-sized array in struct/union
// Cannot generate copy-ctor or copy-assignment operator when UDT contains
// a zero-sized array
#define VC_WARN_NO_4200 VC_WARN_DISABLE(4200)

// C4710: 'function' : function not inlined
// The given function was selected for inline expansion, but the compiler did
// not perform the inlining.
#define VC_WARN_NO_4710 VC_WARN_DISABLE(4710)

// warning C4996: 'sprintf': This function or variable may be unsafe.
// Consider using sprintf_s instead. To disable deprecation,
// use _CRT_SECURE_NO_WARNINGS. See online help for details.
// fopen, ...
#define VC_WARN_NO_4996 VC_WARN_DISABLE(4996)

// warning C4244: 'conversion' conversion from 'type1' to 'type2',
// possible loss of data.
#define VC_WARN_NO_4244 VC_WARN_DISABLE(4244)

// warning C4267: 'var' : conversion from 'size_t' to 'type',
// possible loss of data.
#define VC_WARN_NO_4267 VC_WARN_DISABLE(4267)

// warning C4711: function 'function' selected for automatic inline expansion.
// The compiler performed inlining on the given function, although it was not
// marked as inline.
#define VC_WARN_NO_4711 VC_WARN_DISABLE(4711)

// warning C4819: The file contains a character that cannot be represented
// in the current code page. Save the file in Unicode format.
#define VC_WARN_NO_4819 VC_WARN_DISABLE(4819)

#endif // MUL_BASE_VC_WARN_H_
