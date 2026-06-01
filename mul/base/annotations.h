/**
@file annotations.h

@brief Annotations that help clarify various programming aspects.

Some annocations can't be done using language syntax; some to achieve
portability cross different compilers, some to be less verbose.

@ingroup mulBase

*/

#ifndef MUL_BASE_ANNOTATIONS_H_
#define MUL_BASE_ANNOTATIONS_H_

/// Annotation: global variables.
#define GLOBAL_VAR

/// Annotation: global invariants (const variables).
#define GLOBAL_INV

/*
Thread safety annotations for Clang's thread safety analysis.
 *
Note: When using libstdc++ (GCC's standard library) with Clang,
std::mutex is not annotated with 'capability' attribute, causing
warnings with XLOCK_BY. Options:
  1. Use -stdlib=libc++ (requires libc++ installed)
  2. Suppress warning: -Wno-thread-safety-attributes
  3. Use a custom LOCKABLE mutex wrapper instead of std::mutex
*/

#ifdef __clang__

	/// Indicating access to the given (data) member is lock-protected by the given
	/// lock.
	#define XLOCK_BY(lock) __attribute__((guarded_by(lock)))

	/// Indicating this function will acquire the given exclusive lock(s),
	/// and will not release them.
	#define ACQ_LOCK(...) __attribute__((acquire_capability(__VA_ARGS__)))

	/// Indicating this function will release the given exclusive lock(s).
	#define REL_LOCK(...) __attribute__((release_capability(__VA_ARGS__)))

	/// Indicating this function tries to acquire the given lock(s), returns bool.
	#define TRY_ACQ_LOCK(success, ...) \
		__attribute__((try_acquire_capability(success, __VA_ARGS__)))

	/// Indicating this function should only be called when the given exclusive
	/// lock(s) is/are locked.
	#define WITH_LOCK(...) __attribute__((requires_capability(__VA_ARGS__)))

	/// Indicating this function should only be called when the given shared
	/// lock(s) is/are locked (for reader-writer locks).
	#define WITH_SLOCK(...) \
		__attribute__((requires_shared_capability(__VA_ARGS__)))

	/// Indicating this function must be called WITHOUT holding the given lock(s).
	/// Typically used for functions that acquire and release the lock internally.
	#define EXCL_LOCK(...) __attribute__((locks_excluded(__VA_ARGS__)))

	/// Mark a class/struct as a lockable type.
	#define LOCKABLE __attribute__((capability("mutex")))

	/// Mark a class/struct as a scoped lock (RAII lock guard).
	#define SCOPED_LOCKABLE __attribute__((scoped_lockable))

	/// Disable thread safety analysis for a function.
	/// Use for special cases like constructors or functions that are inherently
	/// thread-safe.
	#define NO_TSA __attribute__((no_thread_safety_analysis))

#else

	/// Indicating access to the given (data) member is lock-protected by the given
	/// lock.
	#define XLOCK_BY(lock)

	/// Indicating this function will acquire the given exclusive lock(s).
	#define ACQ_LOCK(...)

	/// Indicating this function will release the given exclusive lock(s).
	#define REL_LOCK(...)

	/// Indicating this function tries to acquire the given lock(s), returns bool.
	#define TRY_ACQ_LOCK(success, ...)

	/// Indicating this function should only be called when the given exclusive
	/// lock(s) is/are locked.
	#define WITH_LOCK(...)

	/// Indicating this function should only be called when the given shared
	/// lock(s) is/are locked (for reader-writer locks).
	#define WITH_SLOCK(...)

	/// Indicating this function must be called WITHOUT holding the given lock(s).
	#define EXCL_LOCK(...)

	/// Mark a class/struct as a lockable type.
	#define LOCKABLE

	/// Mark a class/struct as a scoped lock (RAII lock guard).
	#define SCOPED_LOCKABLE

	/// Disable thread safety analysis for a function.
	#define NO_TSA

#endif

#ifndef ARG_IN
	#define ARG_IN
#endif

#ifndef ARG_OUT
	#define ARG_OUT
#endif

#ifndef ARG_INOUT
	#define ARG_INOUT
#endif

/// MUST_USE: indicating the caller must check the return value of the annotated
/// function.

#ifndef MUST_USE
	#ifdef __cplusplus
		#define MUST_USE [[nodiscard]]
	#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
		/// C23 supports [[nodiscard]].
		#define MUST_USE [[nodiscard]]
	#elif defined(__GNUC__)
		/// GCC/Clang C support via attribute.
		#define MUST_USE __attribute__((warn_unused_result))
	#else
		#define MUST_USE
	#endif
#endif

/// When used with the return type of a function, it indicates the returned
/// pointer points to a "permanent" object (i.e., a global object such as
/// a global string) that will always stay alive.
/// For C++, constexpr may serve this purpose without needing to use this
/// explicitly in such cases.
#define PTR_PERM

/// Used in class member function return signature, indicating the returned
/// pointer points to memory that is valid when and only when the concerning
/// object is valid -- i.e. the returned pointer is "lifetime bound" to the
/// object.
/// \code{.cpp}
///  struct SomeCls {
///    PTR_LIFETIME_BOUND const char *get_mssg() const { ... }
///  };
///  SomeCls *px; ...
///  auto *mssg = px->get_mssg();
///  // mssg is valid as long as px is valid.
/// \endcode
#define PTR_LIFETIME_BOUND

/// Indicating ownership of the pointer is transferred to the callee (function
/// argument) or to the caller (function return).
/// The new owner must/will take care of managing the object.
/// In C++, use std::unique_ptr<> or move semantics to indicate such ownership
/// transfer whenever possible.
#define PTR_OWNER_XFR

/// Indicating a pointer struct/class member is not owned by an object of the
/// struct/class; must make sure the given pointer is valid during the life time
/// of the object, and is properly destroyed.
/// In C++, use reference member to indicate such requirement whenever possible;
/// in which case annotation of such is not necessary.
#define PTR_BORROWED

/// For C++, it is recommended to use smart-pointers for pointer ownership
/// (transfer) clarification whenever possible; annotations defined here
/// may provide additional clarity.

/// Indicating a function argument (pointer or reference) is used only in the
/// scope of this function invocation, will not be used after the invocation is
/// done.
/// This is default behavior; annotation is optional.
#define ARG_USE_ONCE

/// Indicating a function argument (pointer or reference) is used by the callee
/// for the lifetime of the callee object. However, callee won't take ownership
/// of the argument object -- the caller must take care of its lifetime cycle.
/// Must make sure the argument is valid during the life time of the callee.
/// Use const to indicate it is read-only "borrowing";
/// absence of const means read-write borrowing. Annotation is MUST.
/// In C++, use shared_ptr<> whenever possible for such scenarios.
#define ARG_BORROW

/// Used in member function return signature for "view" types (e.g., string_view,
/// span) that reference data owned by the object. The returned view
/// is valid only while the object is alive AND the referenced member is not
/// modified/reallocated.
/// @code{.cpp}
///  class Foo {
///    std::string name_;
///  public:
///    VIEW_LIFETIME_BOUND std::string_view name() const { return name_; }
///  };
/// @endcode
#define VIEW_LIFETIME_BOUND

/// Indicating a function or all members of a class to be thread-safe.
/// A function should be thread-safe by default.
#define THREAD_SAFE

/// Indicating a function or class is NOT thread-safe.
/// Use when the default assumption of thread-safety does not hold.
#define NO_THREAD_SAFE

/// Indicating this function is not reentrant safe.
/// A function should be reentrant-safe by default.
/// This is for some (very) special cases.
#define NO_REENTRANT

// Sometimes clang's thread-safety analysis may give false alarms or
// warnings that are not relevant in some specific code sections.
/// Macros to disable/enable Clang thread-safety analysis warnings.
#ifdef __clang__
	#define CLANG_DIAG_OFF_THREAD_SAFETY \
		_Pragma("clang diagnostic push") _Pragma( \
				"clang diagnostic ignored \"-Wthread-safety-analysis\"")
	#define CLANG_DIAG_ON_THREAD_SAFETY _Pragma("clang diagnostic pop")
#else
	#define CLANG_DIAG_OFF_THREAD_SAFETY
	#define CLANG_DIAG_ON_THREAD_SAFETY
#endif

#endif	// MUL_BASE_ANNOTATIONS_H_
