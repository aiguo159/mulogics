# mul C/C++ Coding Conventions (aka Style Guide)

## Formatting

Based K&R style, with some modifications.

### Line Length

Break lines at 80 characters, with each tab counted as 4 characters.

### Indentations

Must use tabs for indentations; never use mix of tabs and spaces.

When tab is treated as 4-space wide, long statement should be broken into lines each is no more than 80 characters long.

When a continuing statement is broken into multiple lines (usually because it is too long), subsequent lines should be further indented by 2 tabs.

### Alignment

When the argument list of a function declaration/definition or of a function call is broken into 2 or more lines, indent the 2nd and subsequent line(s) by 2 tabs relative to the 1st line and don't use space(s) to align function arguments.

When defining multiple variables (one per line), space(s) may be used to align variable names and/or assignments within the block of variables.

### Open Brace '{' for Function Definitions {#openBrace}

For function definitions, the open bracket '{' shall be on the same line as the function name for **inline** functions and on the next line for **non-inline** functions.

For long **inline** functions, the open bracket '{' shall be on the next line to improve readability.

For **inline** functions with argument list spanning more than one line, the open bracket '{' shall be on the next line to improve readability.

Note: clang-format can't/doesn't support different treatment of '{' for inline functions and free functions; thus '{' shall be on a new line except for short one-liner.

### One-line Functions

For one-line functions, the whole function body including '{' and '}' may be on the same single line; e.g., `{ return 0; }`.

### One-line if/for/while

For one-line if statements, the whole if statement including "{}" may be on the same single line; e.g., `if (condition) { return 0; }`. Same for else if and else. E.g.,
```
if (condition) { return 0; }
else { return -1; }
```

However, if either body has more than one line, the ending bracket '}' shall be on the next line. E.g.,
```
if (condition) {
	return 0;
} else {
	log_error("condition not met");
	return -1;
}
```

Similar rules apply to for and while statements.

### Line Continuation  {#lineCont}

Don't align the `\' to be at the last position of the line; instead, place 2 spaces in front of '\'. E.g.,
```
#define SomeStuff  \
	ActualStuff
```

Note: not supported by clang-format.

### Indentations in "#if# Block

Use one-tab indentation to improve readability, except for the include guard #ifndef -- don't indent the block. E.g.,

```
#ifndef MUL_BASE_DEFS_H_
#define MUL_BASE_DEFS_H_
#ifdef __GNUC__
	#define GCC_ONLY(...) __VA_ARGS__
#else
	#define GCC_ONLY(...)
#endif
#endif  // MUL_BASE_DEFS_H_
```

## Naming

### Basic Rules

- Use PascalCase for C++ classes; e.g., UsrAccnt.
- Use all-lower cases for C++ namespace.
- Use snake_case for C & C++ functions.
- Use camelCase for variables.
- Use PascalCase with "_c" suffix for C++ concepts, to distinguish them from Classes; e.g., SomeConcept_c.

### typedef & C struct

When using struct or enum in C, typedef shall be used to define a type for the struct or enum, and the typedef-ed name shall be in camelCase style with a "_t" suffix to indicate it is a type. This is to make typedef-ed type names to be consistent with common C types such as uint32_t.

Use camelCase for C-style struct and use CamelCase for C++ classes so the namespace portion in C++ can be used C struct to reduce possibility of name conflicts. E.g., mulUsrAccnt_t in C vs mul::UsrAccnt in C++.

Typedef of C struct shall use either of the following conventions:

```
typedef struct {} mulAbXyz_t;
typedef struct _mulUsrAccnt{} mulUsrAccnt_t;
```

In the 2nd example, the struct name is prefixed with "_" to indicate that this name is not supposed to be used (private) and the "_t" name shall be used instead.

### Enum type

For C, a typedef-ed enum name shall be prefixed with "en" to indicate it is an enum type. For C++, enum names follow the same conventions as class names. E.g.,

```
// C
typedef enum {
} enAccntType_t;

// C++ only
enum AccntType { };
```

If only values of an enum type are used (as constants), there is no need to supply a type name.

Enum values should start with 'e' in camelCase for both C & C++; e.g.,
```
enum { eMulOK = 0, }; // C
namespace mul { enum { eOk = 0, }; } // C++
```

For 'enum class' in C++, values should be in camelCase without the 'e' prefix; e.g.,
```
namespace mul { enum class ReturnCode { ok = 0, ioErr }; } // C++
```

### Constants

Constants defined using old C macros should be in all UPPER_CASE; e.g., `#define MUL_OK 0`.

Constants defined in other means (inside C++ class, via inline in C++ header or in C/C++ source files) should start with `k`; e.g., `const int kMulOk = 0;`.

### C function types

`typedef int (*loggerFn_t)(const char *format, ...);`, or,
`typedef int (loggerFn_t)(const char *format, ...);`


### Abbreviation

While there are different (and opinionated) opinions regarding abbreviations, abbreviations do have some advantages. Use of abbreviations is acceptable and sometimes encouraged when there is no confusion and the abbreviation is obvious or widely recognized.

#### 'using' of template class instantiation

'using' shall be used in place of typedef in C++ to instantiate a template class; the specialized type name shall be in CamelCase style with the "_t" suffix. E.g.,

```
template<class T> class SomeClass;
using SomeSpecialClass_t = SomeClass<UsrAccnt>;
```

One exception is the alias of template class with default template argument(s), use a trailing '_' instead for simplicity:

```
template<class T=int> class SomeClass;
using SomeClass_ = SomeClass<>;
```

### Loose Hungarian-Style Notation

Again there are different (and opinionated) opinions regarding Hungarian notations, it can improve code readability for humans when used properly. When fit, a Hungarian notation style of prefix or suffix may be used; e.g.,

```
// time-out in milli-seconds.
long msTimeOut;  // Recommended.
long timeOutMs;  // OK.
// time-out in micro-seconds.
long usTimeOut;
```

#### Basic types

  * n or i : integer,
  * u : unsigned integer,
  * l : long integer,
  * ul : unsigned long integer,
  * b : boolean,
  * c or ch : char,
  * uc : unsigned char,
  * f : float,
  * d : double,
  * s : string (array of chars, e.g., char *sName[5])
  * p : pointer
  * ps : pointer to a string (e.g., char *psName; psName = sName; )
  * a or ar or arr : array
  * fn : function
  * uX : unsigned integer of certain width, where X can be 8, 16, 32, or 64.

Examples:

```
int nTmp; // a temporary integer
bool bDoLog; // a boolean to indicate if logging should be done or not
uint64_t u64PktRcvdCnt; // received packet count
```

#### Other common types

  * d : date
  * t : time
  * dt : date time
  * ms : time in milli-second
  * us : time in micro-second

### Names for function pointer variables

Variables of function pointer variable should follow naming conventions for function names, with a "fn"/"pf" prefix or suffix.

```
loggerFn_t fn_log_to_console = printf;
loggerFn_t *pf_log = printf;
```

In C++, use "pf" for function pointers and "fn" for function object (functor).

### "Private" class variable & struct member

Add "_" prefix.

### Global variables

For static global variables within a file scope, add "s_" prefix.

For a true global variable (non-static variable in a file outside of any function scope), its name shall either be prefixed with "g_" to indicate this is a "global" variable or "_g_" to indicate this is a private global variable that shall only be referenced internal to a particular module (a collection of source files). Though module creator may provide access to it via macro or (inline) function interface. True globals must be annotated with GLOBAL macro.

### C++ class member variables

Member variables of a C++ class should be suffixed with "_" to indicate they are member of a class. The rest of a member variable's name shall follow the conventions listed above. TBD: argument can be made that this should be optional [^suffix].


### On Function Names

Function names shall follow std C/C++ convention to use all lower case with "_" as connectors, i.e., snake_case.

Very often C files are organized into different groups to implement different "modules" or "libraries". It is encouraged to use a brief module name as a common prefix for public functions in that group. This usually makes code more readable, and is often necessary to avoid naming conflict.

For example, for a group of functions to implement a vector data struct, all functions may be prefixed by "vec_"; e.g., vec_find(), vec_init(). Another group of functions for a map data structure may be prefixed with "map_"; e.g., map_find(), map_init().

To further avoid naming conflict, one can add another prefix of library name abbreviation to function names. For example, one may call his version of data structure library (vector, map) "Mulogics Library" (mul) and name those functions as mul_vec_find(), mul_map_find(). If Joe has his version of library called "Joe's C Library" (jcl), his functions can be named as jcl_vec_find(), jcl_map_find(). This is often a good practice for large software project. Supply your own version of more creative names.

For C++, namespace and class name serve this purpose and there is no need to do so for C++ class member functions or free functions enclosed inside namespace(s).


### File Names

See <https://google.github.io/styleguide/cppguide.html#File_Names>. Exception: don't use "-" in file names, use "_" always.


## Comments

Don't prefix a line with '*' in multi-line comments -- they don't add anything except for extra bytes. Simply do this:
```
/** Multi-line comments.
One more line.
Another line.
*/
```

Use 2 spaces to separate same-line comments; e.g.,
```
int x = 1;  // x is 1
```

### Verb forms for function/method documentation/specification

Use verbs in third-person form (*descriptive*) to define what the method does (gets, lists, creates, searches), rather than 2nd person (*prescriptive*) to describe what a developer would use it to do (get, list, create, search) -- i.e., in 3rd person declarative rather than 2nd person imperative [^gg_verb] [^or_guide].


## Misc

### Header File Ordering

Headers are divided into 4 groups, separated by a blank line:
  * **Group 0** (not always present): The header of the implementation `.c`/`.cpp` file currently being written (e.g., `abc.h` inside `abc.c`).
  * **Group 1**: Standard C/C++ library headers.
  * **Group 2**: External library headers.
  * **Group 3**: Local `mul/` headers.

Within each group, files must be sorted alphabetically.

### Include Guard

Both the use of `'#pragma once'` and the old style `#ifdef` include-guard are acceptable; sometimes `#ifdef` include-guard is needed under certain scenarios. When using the old style, the name of the include guard shall follow this convention: FULL_PATH_FILE_NAME_, in all upper case; e.g., `MUL_BASE_DEFS_H_` (for mul/base/defs.h), `MUL_BASE_ERROR_HPP_` (for mul/base/error.hpp).


[^suffix]: The main purpose of using "_" suffix or "m_" prefix is to distinguish class members from local & global variables inside a class member function. However, it is often straight-forward to know if a variable is a local/global variable or a class member in that context since most of the time a function body is expected to be short. Outside of class member functions, class member variables are always accessed through "." or "->" -- hence the suffix or prefix doesn't really give much advantage. For that reason, it shall not be made a "must".

[^gg_verb]: ["Verb forms in reference documentation" in Google Documentation Style Guide](https://developers.google.com/style/reference-verbs)

[^or_guide]: [Javadoc Style Guide](https://www.oracle.com/technical-resources/articles/java/javadoc-tool.html#styleguide)
