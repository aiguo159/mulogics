/**
@file constructor_pri.h
@ingroup mulBase

@brief Constructor/destructor with priority.

### Guide

- Priority constructors are run lowest-priority first; priority destructors
are run lowest-priority last.
- When constructor/destructor functions are from another C file (other then
where main() is defined), need to use DECL_CONSTRUCTOR_PRI() &
DECL_DESTRUCTOR()_PRI to declare them in a header file and include it in the
C file where main() is defined. No need to do so in Linux kernel.

### Notes

In this implementation for Linux kernel, priority destructors are managed
manually: for each destructor, a companion constructor function is created
to put the destructor into a sorted list; the function mul_destructor_pri_run()
needs to be manually called to run all the destructors.
Gcc puts all priority constructors sorted in the .init section ahead of
all "regular" constructors, thus priority constructors are invoked ahead of
regular constructors; for this reason, mul_destructor_pri_run() should be
called after all regular constructors are run.

This is due to the following:
- In Linux kernel module, when there is no regular destructor function, even
there are priority destructor functions, gcc does NOT put those destructor
functions in the .fini section though they do appear in the symbol table;
however, when there is at least one regular destructor function, gcc will put
both regular destructor function(s) and priority destructor function(s) in
the .fini section.
- In Linux kernel module, when priority destructor functions appear in
the .fini section, they are not sorted according to priority.

Priority destructors are not natively supported by msvc.
*/

#ifndef MUL_BASE_CONSTRUCTOR_PRI_H_
#define MUL_BASE_CONSTRUCTOR_PRI_H_

#include "mul/base/constructor.h"
#include "mul/base/defs.h"
#include "mul/base/sl_list.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_MSC_VER) || defined(__KERNEL__)

	typedef struct _mulConstructorEnt{
		slListHead_t list;
		int nPriority;
		mulVoidFn_t *fn_constructor;
		const char *psFnName;
	} _mulConstructorEnt_t;

	#define _CONSTRUCTOR_ENT_IS_LT(lstPtr1, lstPtr2)  \
	(((_mulConstructorEnt_t*)(lstPtr1))->nPriority  \
			< ((_mulConstructorEnt_t*)(lstPtr2))->nPriority)

	#define _CONSTRUCTOR_ENT_IS_GE(lstPtr1, lstPtr2)  \
	(((_mulConstructorEnt_t*)(lstPtr1))->nPriority  \
			>= ((_mulConstructorEnt_t*)(lstPtr2))->nPriority)

	extern GLOBAL_VAR slListHead_t _g_mulDestructorEntListHead;

	static inline void constructor_list_run(slListHead_t *list)
	{
		slListHead_t *pEnt;
		SL_LIST_FOR_EACH_G(list->pNext, pEnt) {
			_mulConstructorEnt_t *px = (_mulConstructorEnt_t*)pEnt;
			px->fn_constructor();
		}
	}

#endif

#ifdef _MSC_VER

	extern GLOBAL_VAR slListHead_t _g_mulConstructorEntListHead;

	#define CONSTRUCTOR_PRI(cons_fn_name, fn_priority)  \
	void cons_fn_name(void);  \
	static _mulConstructorEnt_t _constructorEnt_##cons_fn_name =  \
		{ {0}, fn_priority, cons_fn_name, #cons_fn_name };  \
	void __cdecl _constructor_ent_##cons_fn_name(void)  \
	{ SL_LIST_ORDERED_INSERT(&_g_mulConstructorEntListHead,  \
			&_constructorEnt_##cons_fn_name.list,  \
			_CONSTRUCTOR_ENT_IS_LT);  \
	} \
	__declspec(allocate(".CRT$XCU"))  \
	static void (__cdecl *cons_fn_name##_)(void) =  \
			_constructor_ent_##cons_fn_name; \
	void cons_fn_name(void)

	#define DESTRUCTOR_PRI(dstr_fn_name, fn_priority)  \
	void dstr_fn_name(void); \
	static _mulConstructorEnt_t _destructorEnt_##dstr_fn_name =  \
		{ {0}, fn_priority, dstr_fn_name, #dstr_fn_name };  \
	void __cdecl _destructor_ent_##dstr_fn_name(void)  \
	{ SL_LIST_ORDERED_INSERT(&_g_mulDestructorEntListHead,  \
			&_destructorEnt_##dstr_fn_name.list,  \
			_CONSTRUCTOR_ENT_IS_GE);  \
	} \
	__declspec(allocate(".CRT$XCU"))  \
	static void (__cdecl *dstr_fn_name##_)(void) =  \
		_destructor_ent_##dstr_fn_name;  \
	void dstr_fn_name(void)

#elif defined(__GNUC__)

	#if defined(__KERNEL__)

	// Apparently gcc puts priority constructors in .init section sorted,
	// so we don't need to sort them ourselves.
		/*#define CONSTRUCTOR_PRI(cons_fn_name, fn_priority)  \
		void __mul_constructor_ ## cons_fn_name(void);  \
		static _mulConstructorEnt_t _constructorEnt_##cons_fn_name =  \
			{ {0}, fn_priority, _mul_constructor_ ## cons_fn_name,  \
					#cons_fn_name }; \
		__attribute__((constructor)) void _mul_consfn_reg_##cons_fn_name(void) \
		{ SL_LIST_ORDERED_INSERT(&_g_mulConstructorEntListHead,  \
				&_constructorEnt_##cons_fn_name.list,  \
				_CONSTRUCTOR_ENT_IS_LT);  \
		}  \
		void _mul_constructor_ ## cons_fn_name(void)
		*/
		#define CONSTRUCTOR_PRI(cons_fn_name, fn_priority)  \
		void _mul_constructor_ ## cons_fn_name(void)  \
				__attribute__((constructor(fn_priority)));  \
		void _mul_constructor_ ## cons_fn_name(void)

		#define DESTRUCTOR_PRI(dstr_fn_name, fn_priority)  \
		void _mul_destructor_ ## dstr_fn_name(void);  \
		static _mulConstructorEnt_t _destructorEnt_ ## dstr_fn_name =  \
			{ {0}, fn_priority, _mul_destructor_ ## dstr_fn_name,  \
					#dstr_fn_name };  \
		void _mul_desfn_reg_##dstr_fn_name(void);  \
		__attribute__((constructor)) void _mul_desfn_reg_##dstr_fn_name(void)  \
		{ SL_LIST_ORDERED_INSERT(&_g_mulDestructorEntListHead,  \
				&_destructorEnt_ ## dstr_fn_name.list,  \
				_CONSTRUCTOR_ENT_IS_GE);  \
		}  \
		void _mul_destructor_ ## dstr_fn_name(void)

		// For kernel, need to call this to run all priority destructors.
		void mul_destructor_pri_run(void);

	#else

		#define CONSTRUCTOR_PRI(cons_fn_name, fn_priority)  \
		void cons_fn_name(void) __attribute__((constructor(fn_priority)));  \
		__attribute__((__unused__)) void cons_fn_name(void)

		#define DESTRUCTOR_PRI(dstr_fn_name, fn_priority)  \
		void dstr_fn_name(void) __attribute__((destructor(fn_priority)));  \
		__attribute__((__unused__)) void dstr_fn_name(void)

	#endif

#else

	#error "CONSTRUCTOR_PRI is only defined for GCC and Microsoft Visual C/C++."

#endif

#if defined(__KERNEL__)

#define DECL_CONSTRUCTOR_PRI(cons_fn_name)
#define DECL_DESTRUCTOR_PRI(dstr_fn_name)

#else

#define DECL_CONSTRUCTOR_PRI(cons_fn_name)  \
extern void cons_fn_name(void);  \
static void *UNUSED_VAR(_fn_ptr_to_constructor_pri ## cons_fn_name)  \
		= (void*)&cons_fn_name;

#define DECL_DESTRUCTOR_PRI(dstr_fn_name)  \
extern void dstr_fn_name(void);  \
static void *UNUSED_VAR(_fn_ptr_to_destructor_pri ## dstr_fn_name)  \
		= (void*)&dstr_fn_name;

#endif

#ifdef __cplusplus
}  // extern "C"
#endif

#endif // MUL_BASE_CONSTRUCTOR_PRI_H_
