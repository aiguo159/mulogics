/**
@file constructor.h

@brief Constructor & destructor functions.

### Guide

When constructor/destructor functions are from another C file (other then where
main() is defined), need to use DECL_CONSTRUCTOR() & DECL_DESTRUCTOR() to
declare them in a header file and include it in the C file where main() is
defined.

In Linux kernel, don't define any functions with the prefix of "YG_mul_constr_"
or "WK_mul_destr_" -- there are used to identify constructor & destructor
functions.

### Test notes

- GCC fails with >80k constructors ("internal compiler error").
"Sectioning" them doesn't help:
Putting 1k static constructor functions into a section, and 1k static data (int)
into a section, GCC compiles with 75k constructors and static integers, fails
at 76k ("internal compiler error").
- MS Visual C++ (Visual Studio C++ 2010 Express, it can compile with 300k
constructor functions (along with 300k static int) (in default sections), with
"/bigobj" option. Likely it can go higher.



### References:
- https://www.gonwan.com/2014/02/13/prepost-main-function-call-implementation-in-c/

@ingroup mulBase
*/

#ifndef MUL_BASE_CONSTRUCTOR_H_
#define MUL_BASE_CONSTRUCTOR_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _MSC_VER

	#pragma section(".CRT$XCU",read)

	#define CONSTRUCTOR(cons_fn_name)  \
	void __cdecl cons_fn_name(void);  \
	__declspec(allocate(".CRT$XCU"))  \
		void (__cdecl *cons_fn_name##_)(void) = cons_fn_name;  \
	void __cdecl cons_fn_name(void)

	#define DESTRUCTOR(dstr_fn_name) \
	void dstr_fn_name(void); \
	void dstr_fn_name ## _constructor(void) { atexit(dstr_fn_name); }  \
	__declspec(allocate(".CRT$XCU")) static void (* _array ## dstr_fn_name)(void) \
			= dstr_fn_name ## _constructor;  \
	void dstr_fn_name(void)

#elif defined(__KERNEL__)

	#define CONSTRUCTOR(cons_fn_name)  \
	void YG_mul_constr_ ## cons_fn_name(void);  \
	__attribute__((constructor)) void YG_mul_constr_ ## cons_fn_name(void)

	#define DESTRUCTOR(dstr_fn_name)  \
	void WK_mul_destr_ ## dstr_fn_name(void);  \
	__attribute__((destructor)) void WK_mul_destr_ ## dstr_fn_name(void)

	// For Linux kernel, .init and .fini functions are not called
	// automatically, need to call the following functions to "manually"
	// to invoke constructor functions and destructor functions.

	/// Run all constructor functions.
	void mul_constructors_run(void);

	/// Run all destructor functions.
	void mul_destructors_run(void);

#elif defined(__GNUC__)

	#define CONSTRUCTOR(cons_fn_name) \
	__attribute__((constructor)) void cons_fn_name(void)

	#define DESTRUCTOR(dstr_fn_name) \
	__attribute__((destructor)) void dstr_fn_name(void)


#else
	#error "CONSTRUCTOR is only defined for GCC and Microsoft Visual C/C++."
#endif

#if defined(__KERNEL__)

	void mul_constructors_run(void);

	void mul_destructors_run(void);

	#define DECL_CONSTRUCTOR(cons_fn_name)
	#define DECL_DESTRUCTOR(dstr_fn_name)

	#define RUN_CONSTRUCTOR(cons_fn_name) YG_mul_constr_ ## cons_fn_name()
	#define RUN_DESTRUCTOR(dstr_fn_name)  WK_mul_destr_  ## dstr_fn_name()

#else

	#define DECL_CONSTRUCTOR(cons_fn_name)  \
	extern void cons_fn_name(void);  \
	static void *UNUSED_VAR(__fn_ptr_to_constructor ## cons_fn_name) =  \
		(void*)&cons_fn_name;

	#define DECL_DESTRUCTOR(dstr_fn_name)  \
	extern void dstr_fn_name(void);  \
	static void *UNUSED_VAR(__fn_ptr_to_destructor ## dstr_fn_name) =  \
		(void*)&dstr_fn_name;

	#define RUN_CONSTRUCTOR(cons_fn_name) cons_fn_name()
	#define RUN_DESTRUCTOR(dstr_fn_name)  dstr_fn_name()

#endif

#ifdef __cplusplus
}  // extern "C"
#endif

#endif // MUL_BASE_CONSTRUCTOR_H_
