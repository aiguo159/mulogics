/**
@file cpp_fix.hpp

@ingroup mulLnxKnl
*/

#ifndef MUL_BASE__LINUX_CPP_FIX_HPP_
#define MUL_BASE__LINUX_CPP_FIX_HPP_

#ifdef __cplusplus

// Fix for true & false defined in <linux/stddef.h>
#define false _FALSE
#define true _TRUE
#include <linux/stddef.h>
#undef false
#undef true

// Fix for "typedef _Bool bool" in <linux/types.h>.
typedef bool _Bool;
#define bool BOOL;
#include <linux/types.h>
#undef bool

extern "C" {
	// Fix for "extern asmlinkage" in <linux/printk.h>.
	#include <linux/linkage.h>
	#undef asmlinkage
	#define asmlinkage
	#include <linux/printk.h>
}

#if 0
// The following declarations are a compensation for the lack of `__builtin_types_compatible_p` in C++.
// All the template magic is copied from <type_traits>
namespace cpp_glue {
    template<typename, typename>
    struct is_same { static const bool value = false; };

    template<typename T>
    struct is_same<T, T> { static const bool value = true; };

    // Remove the const qualifier
    template<typename T>
    struct remove_const { typedef T type; };
    template<typename T>
    struct remove_const<T const> { typedef T type; };

    // Remove the volatile qualifier
    template<typename T>
    struct remove_volatile { typedef T type; };
    template<typename T>
    struct remove_volatile<T volatile> { typedef T type; };

    // Remove both const and volatile
    template<typename T>
    struct remove_cv
    {
        typedef typename
        remove_const<typename remove_volatile<T>::type>::type type;
    };
}

#define __builtin_types_compatible_p(a, b)  \
	cpp_glue::is_same<typename cpp_glue::remove_cv<a>::type,  \
			typename cpp_glue::remove_cv<b>::type>::value

//#define typeof __typeof__

// Fix for using "new" as of function parameter name.
#define new _new

extern "C" {
	#include <linux/string.h>
}
/*
#undef READ_ONCE
#define READ_ONCE(x)  \
({  			\
	union { void *__val; char __c[1]; } __u;  \
	__read_once_size_nocheck(&(x), __u.__c, sizeof(x));  \
	smp_read_barrier_depends();  \
	__u.__val;  \
})

extern "C" {
	#include <linux/list.h>
}
*/

#undef new
#undef __builtin_types_compatible_p
//#undef typeof

#endif

#endif  // __cplusplus

#endif  // MUL_BASE__LINUX_CPP_FIX_HPP_
