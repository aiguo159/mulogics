# libc++ Static Destruction Order Issue with std::locale

## Problem

Programs compiled with Clang/libc++ segfault during exit, while the same code
compiled with GCC/libstdc++ works fine.

### Symptom

```
Program received signal SIGSEGV, Segmentation fault.
#0  release () at .../libcxx/src/locale.cpp:522
#1  ~locale () at .../libcxx/src/locale.cpp:529
#2  ~ios_base () at .../libcxx/src/ios.cpp:200
#3  __run_exit_handlers (...)
```

### Root Cause

**Static destruction order fiasco** involving `std::ostream` and `std::locale`.

In libc++, `std::ostream` (via `std::ios_base`) holds a reference to a global
`std::locale` object. When a program has global/static objects that inherit
from or contain `std::ostream`:

1. Static destructors run in reverse initialization order
2. The global locale infrastructure may be destroyed first
3. When the `std::ostream`-derived object is destroyed, its destructor
   (`~ios_base()`) tries to release the locale reference
4. **SEGFAULT** — the locale has already been destroyed

libstdc++ handles this differently (likely via reference counting or different
destruction ordering), which is why GCC-compiled binaries don't crash.

## Solution

Use the **Meyers singleton** pattern with intentional leak for global objects
that contain `std::ostream`:

```cpp
// WRONG: Global variable with std::ostream member
inline GLOBAL_VAR NullLogger _g_nullLogger{};

// CORRECT: Meyers singleton that never destructs
inline NullLogger &_g_null_logger_ref() noexcept {
    static NullLogger *pNullLogger = new NullLogger{};
    return *pNullLogger;
}
```

The object is allocated on the heap and intentionally never deleted. This
avoids the static destruction order problem entirely.

### Why Intentional Leak is Acceptable

1. The object lives for the entire program lifetime anyway
2. The OS reclaims all memory on process exit
3. No destructor runs = no destruction order issues
4. Memory sanitizers can be configured to ignore known intentional leaks

## Lesson

This issue may affect any global/static object containing `std::ofstream`, `std::ostringstream`,  or other stream types.

## References

- [Static Initialization Order Fiasco](https://isocpp.org/wiki/faq/ctors#static-init-order)
- [Meyers Singleton](https://www.aristeia.com/Papers/DDJ_Jul_Aug_2004_revised.pdf)
