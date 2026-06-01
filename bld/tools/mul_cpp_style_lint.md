# mul C++ Style Tools

This directory contains Python tools for checking and auto-correcting C++ code
style according to the mul coding conventions defined in `docs/coding_conventions.md`.

## Tools Overview

| Tool | Purpose |
|------|---------|
| `mul_cpp_style_chk.py` | Check for style violations (read-only) |
| `mul_cpp_lint.py` | Auto-correct style violations |
| `mul_cpp_style.py` | Shared module (not run directly) |

## Quick Start

```bash
# Check a single file
python3 bld/tools/mul_cpp_style_chk.py mul/base/defs.h

# Check a directory recursively
python3 bld/tools/mul_cpp_style_chk.py --dir mul/base --recursive

# Auto-correct a file (output to stdout)
python3 bld/tools/mul_cpp_lint.py mul/base/example.hpp

# Auto-correct a file in-place
python3 bld/tools/mul_cpp_lint.py -i mul/base/example.hpp

# Auto-correct a directory in-place
python3 bld/tools/mul_cpp_lint.py -i --dir mul/base --recursive
```

## Style Checks

### Severity Levels

| Level | Description |
|-------|-------------|
| **error** | Must be fixed; likely causes issues |
| **warning** | Should be fixed; violates conventions |
| **info** | Optional; minor style preference |

### Indentation & Whitespace

| Rule | Severity | Description | Auto-Fix |
|------|----------|-------------|----------|
| `indent-tabs` | error | Use tabs for indentation, not spaces | ✅ |
| `indent-mixed` | error | No mixed tabs/spaces (space before tab) | ✅ |
| `trailing-ws` | warning | No trailing whitespace | ✅ |
| `line-length` | info | Lines should not exceed 80 chars (tab=4) | ⚠️ `--line-len` |

### Comments

| Rule | Severity | Description | Auto-Fix |
|------|----------|-------------|----------|
| `comment-spacing` | warning | 2 spaces before same-line `//` comments | ✅ |
| `comment-asterisk` | warning | Don't prefix lines with `*` in multi-line comments | ✅ |
| `line-cont` | warning | 2 spaces before line continuation `\` | ✅ |

### Include Guards

| Rule | Severity | Description | Auto-Fix |
|------|----------|-------------|----------|
| `include-guard` | error | Guard must be UPPER_CASE, end with `_`, no leading `_` | ✅ |
| `include-guard-name` | error | Guard must match path: `MUL_BASE_DEFS_H_` for `mul/base/defs.h` | ✅ |

### File Names

| Rule | Severity | Description | Auto-Fix |
|------|----------|-------------|----------|
| `file-name` | info | Use `_` not `-` in file names | ❌ |

### Preprocessor

| Rule | Severity | Description | Auto-Fix |
|------|----------|-------------|----------|
| `pp-indent` | info | Indent `#if/#else/#endif` blocks with tabs before `#` | ⚠️ `--pp-indent` |

### Naming Conventions

| Rule | Severity | Description | Auto-Fix |
|------|----------|-------------|----------|
| `naming-class` | warning | C++ classes use PascalCase | ⚠️ `--cls-name` |
| `naming-namespace` | warning | Namespaces use all lowercase | ❌ |
| `naming-enum` | info | C enums have `en` prefix and `_t` suffix | ❌ |
| `naming-typedef` | warning | Typedef structs have `_t` suffix | ❌ |
| `naming-concept` | info | C++ concepts have `_c` suffix | ❌ |
| `naming-global` | info | Global variables have `g_` or `_g_` prefix | ⚠️ `--var-name` |

**Not yet implemented** (requires complex parsing):
- Function names (snake_case)
- Variable names (camelCase)
- Class data member trailing `_`

Use **clang-tidy** with `.clang-tidy` config for these checks (see below).

**Legend:**
- ✅ Auto-fixed by default
- ⚠️ Auto-fixed with command-line option
- ❌ Not auto-fixed (requires manual intervention or complex refactoring)

## mul_cpp_style_chk.py - Style Checker

Checks files for style violations without modifying them.

### Usage

```bash
python3 mul_cpp_style_chk.py [OPTIONS] [FILES...]
python3 mul_cpp_style_chk.py --dir DIRECTORY [--recursive]
```

### Options

| Option | Description |
|--------|-------------|
| `--dir, -d DIR` | Directory to check |
| `--recursive, -r` | Recursively check directories |
| `--severity, -s LEVEL` | Minimum severity to report: `error`, `warning`, `info` (default: `info`) |
| `--quiet, -q` | Only print summary |
| `--stats` | Print statistics by rule |

### Exit Codes

| Code | Meaning |
|------|---------|
| 0 | No violations found |
| 1 | Violations found |
| 2 | Error (e.g., file not found) |

### Examples

```bash
# Check single file
python3 mul_cpp_style_chk.py mul/base/defs.h

# Check directory, only show errors and warnings
python3 mul_cpp_style_chk.py --dir mul --recursive --severity warning

# Quiet mode with statistics
python3 mul_cpp_style_chk.py --dir mul/base -r --quiet --stats
```

## mul_cpp_lint.py - Style Linter (Auto-Corrector)

Auto-corrects style violations. By default, outputs corrected content to stdout
(like clang-format). Use `-i` to edit files in-place.

### Usage

```bash
python3 mul_cpp_lint.py <file.cpp>                    # Output to stdout
python3 mul_cpp_lint.py <file.cpp> > corrected.cpp    # Redirect to file
python3 mul_cpp_lint.py -i <file1.cpp> [file2.cpp...] # Edit in-place
python3 mul_cpp_lint.py -i --dir DIRECTORY [--recursive]
```

### Options

| Option | Description |
|--------|-------------|
| `-i, --in-place` | Edit files in-place (default: output to stdout) |
| `--dir, -d DIR` | Directory to lint |
| `--recursive, -r` | Recursively lint directories |
| `--quiet, -q` | Suppress diagnostics (with -i: only summary) |

#### Optional Corrections (Code Changes)

These options enable corrections that modify actual code identifiers:

| Option | Description |
|--------|-------------|
| `--cls-name` | Correct class/struct naming to PascalCase |
| `--fun-name` | Correct function naming to snake_case |
| `--var-name` | Correct variable naming conventions |

#### Optional Corrections (Formatting)

| Option | Description |
|--------|-------------|
| `--line-len` | Attempt to fix long lines (experimental) |
| `--bracket` | Correct open bracket `{` placement (context-aware) |
| `--pp-indent` | Correct preprocessor directive indentation |

**`--bracket` details:**
- In-class inline functions: `{` on same line as `)`
- Out-of-class functions: `{` on new line
- Empty bodies `{}` and one-liners are preserved

```cpp
// In-class (--bracket ensures { on same line)
class Foo {
    void bar() {  // <-- same line
        // ...
    }
};

// Out-of-class (--bracket ensures { on new line)
void Foo::baz()
{                 // <-- new line
    // ...
}
```

### Exit Codes

| Code | Meaning |
|------|---------|
| 0 | No changes needed |
| 1 | Changes were made (or would be made) |
| 2 | Error (e.g., file not found) |

### Examples

```bash
# Output corrected file to stdout
python3 mul_cpp_lint.py mul/base/example.hpp

# Compare with original (like clang-format)
diff mul/base/example.hpp <(python3 mul_cpp_lint.py mul/base/example.hpp)

# Edit file in-place
python3 mul_cpp_lint.py -i mul/base/example.hpp

# Edit directory in-place with preprocessor indentation fix
python3 mul_cpp_lint.py -i --dir mul/base --recursive --pp-indent

# Quiet mode (suppress diagnostics)
python3 mul_cpp_lint.py -q mul/base/example.hpp > corrected.hpp
```

## mul_cpp_style.py - Shared Module

This module contains shared code used by both tools:

- `Severity` enum - ERROR, WARNING, INFO
- `Violation` dataclass - Represents a single violation
- `find_files()` - Find source files in a directory
- `derive_include_guard_suffix()` - Derive expected include guard from path
- `read_file_content()` - Read file with error handling
- `is_include_guard_ifndef()` - Detect include guard pattern

### Constants

- `SOURCE_EXTENSIONS` - File extensions to process: `.c`, `.cpp`, `.h`, `.hpp`, `.cc`, `.cxx`
- `KNOWN_ROOTS` - Known root directories for path matching: `mul/`, `mxp/`, `boost/`, `playground/`
- `STL_ALLOWED_NAMES` - STL-compatible class names allowed as snake_case

## Coding Conventions Reference

See `docs/coding_conventions.md` for the full coding conventions documentation.

### Key Rules Summary

1. **Indentation**: Use tabs, not spaces
2. **Line length**: 80 characters max (tab = 4 spaces)
3. **Comments**: 2 spaces before same-line `//` comments
4. **Include guards**: `FULL_PATH_FILE_NAME_` in UPPER_CASE (e.g., `MUL_BASE_DEFS_H_`)
5. **File names**: Use `_` not `-` (snake_case)
6. **Classes**: PascalCase (e.g., `UsrAccnt`)
7. **Namespaces**: all lowercase
8. **Functions**: snake_case
9. **Variables**: camelCase
10. **Concepts**: PascalCase with `_c` suffix (e.g., `SomeConcept_c`)

## clang-tidy - Naming Convention Checks

For naming conventions that require AST-based parsing (function names, variable names,
class member suffixes), use **clang-tidy** with the `.clang-tidy` config in the
workspace root.

### What clang-tidy Checks

| Identifier | Convention | Example |
|------------|------------|---------|
| Classes/Structs | PascalCase | `UserAccount` |
| Functions/Methods | snake_case | `get_user_name` |
| Variables/Parameters | camelCase | `userName` |
| Class members | camelCase + `_` suffix | `userName_` |
| Namespaces | lowercase | `mul` |
| Global variables | `g_` prefix + camelCase | `g_instance` |
| Concepts | PascalCase + `_c` suffix | `Hashable_c` |
| Typedefs | PascalCase + `_t` suffix | `UserId_t` |

### Usage

```bash
# Check a single file
clang-tidy mul/base/defs.hpp

# Check with auto-fix
clang-tidy --fix mul/base/defs.hpp

# Check with compile_commands.json (recommended)
clang-tidy -p build/ mul/base/defs.hpp
```

### Generating compile_commands.json

For accurate parsing, generate a compilation database:

```bash
# With Bazel (using hedron compile commands)
bazel run @hedron_compile_commands//:refresh_all

# With CMake
cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ..
```

### Combined Workflow

For complete style checking, use both tools:

```bash
# 1. Fix whitespace/formatting with mul_cpp_lint
python3 bld/tools/mul_cpp_lint.py --dir mul/base --recursive

# 2. Check naming conventions with clang-tidy
clang-tidy mul/base/*.hpp mul/base/*.cpp
```
