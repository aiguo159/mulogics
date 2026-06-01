## mul: MU-Logics Library

The MU-Logics library contains various foundational definitions & facilities, data structures, networking & communication components, network protocol-processing building blocks, experimental Linux-kernel support.

### Repository Layout

- bld/: Build definitions, helper scripts, Doxygen configuration, kernel make fragments.
- boost/: Additions/enhancements around Boost libraries, under Boost namespaces.
- docs/: Documentations including coding conventions, design notes, test & use guides etc.
- mul/: MU-logics' Library, main source tree.
    - base/: Foundational C/C++ utilities including definitions, errors, logging, unit tests, various helpers and containers.
    - asx/: Application Support & eXtra utility libraries.
    - dsa/: Data Structure & Algorithms.
    - ncm/: Networking, Communication, & Messaging.
    - p3l/: Packet & Protocol Processing (p3) Library.
    - stats/: Statistics processing.
    - linux/: Std-C and C++ in the Linux kernel.
        - kernel/: C++ "runtime" for the kernel; utils and compatibility layer.
        - stdc/: Standard C Library headers.
        - stdc++/: Standard C++ Library headers & implementation.
    - str/: String processing.
    - sys/: System including OS.
    - test/: Helper/tools for testing; feature & perf testing.
    - utils/: Utilities.
- mxp/: Experimental code.
- playground/
- third_party/: build files and sanity tests for external 3rd party dependencies.
- test/: additional tests; testing infrastructure tools.

### Build

mul uses the Bazel build system -- Bazel's workflow and all its glory and pitfalls apply here.

Personally I prefer using out-of-tree build directories so the source (git) directory is kept in "pristine" state. Some scripts and a Makefile are provided to help with that. The Makefile expects certain sibling out-of-tree build directories that symlink back to the source tree -- created by the helper script bld/setup_bld_dirs.sh.

Create the build directories once:

```bash
./bld/setup_bld_dirs.sh
```

This creates sibling directories such as:
- `../mux-bld-dbg/` — GCC debug build.
- `../mux-bld-opt/` — GCC optimized build.
- `../mux-bld-clo/` — clang optimized build.


#### Common Bazel Commands

Run Bazel from the relevant build directory:

```bash
cd ../mux-bld-dbg
bazel build --config=dbg //...
bazel test --config=dbg //...
```

Optimized GCC build:

```bash
cd ../mux-bld-opt
bazel build --config=opt //...
bazel test --config=opt //...
```

During development stage of a feature/functionality, most likely one wants to primarily use debug build (before verification/testing in optimized build and checking using other compiler):

```bash
cd ../mux-bld-dbg
bazel test --config=dbg //mul/base:ternary_unit
```

#### Makefile Shortcuts

The top-level `Makefile` wraps common workflows:

```bash
make help
make dbg | opt | clo
make test-dbg | test-opt | test-clo
make docs
```

Kernel-oriented workflows are also available:

```bash
make knl-opt
make knl-dbg
make knl
```

#### Documentation

Generate Doxygen documentation with:

```bash
make docs
```

or directly:

```bash
./bld/dox/bld_docs.sh
```

Generated documentation is written under the sibling documentation output tree
created by the build setup.


### Testing

The project uses two main unit-test styles:

- **Homegrown MUL unit framework**: lightweight tests using `mul/base/unit.h`
  and `TEST_FN(...)`; test files usually end in `_unit.cpp` or `_unit.c`.
- **GoogleTest / GoogleMock**: used where richer test features are useful;
  test files usually end in `_test.cpp`.

Examples:

```bash
cd ../mux-bld-dbg
bazel test --config=dbg //mul/base:error_unit
bazel test --config=dbg //mul/base:alloc_observer_unit
```

The homegrown unit framework (mul/base/unit.h) can run in Linux kernel.


### Coding Conventions

See `docs/c_c++_coding_conventions.md` for the full style guide. Highlights:

- Use tabs for indentation; don't align function declarations or calls spanning
  multiple lines (only indentations).
- Keep lines around 80 columns, counting tabs as 4 columns.
- Mostly K&R-like formatting with some specific brace rules.
- C++ classes use `PascalCase`; namespaces and functions generally use
  lower-case / `snake_case`.
- Variable names follow camelCase; C++ class data members generally use a trailing underscore, e.g. `value_`.
- File names use underscores, not hyphens.
- Prefer brief, useful comments over excessive commentary.

Common abbreviations are documented in `docs/abbreviations.md`.


### Key Base Facilities

`mul/base/` is the foundation for most other modules.  Notable facilities
include:

- **Definitions and annotations**: portability helpers, type definitions, and pointer/lifetime annotations.
- **Assertions and diagnostics**: C and C++ assertion helpers, debug-only code, and structured logging utilities.
- **Unit tests**: minimal test framework suitable for C, C++, and some kernel workflows.
- **Error handling**: `Error`, `ColoError`, allocator-aware detail objects, standard-library and Boost error-code bridges, and error & exception tracing.
- **Allocator utilities**: allocation observers, limiting allocators.
- **Counter and container helpers**: array counters, linked lists, queues, and small data-structure utilities.
- **String/output helpers**: compile-time string literals, object-to-stream adapters, and string conversion helpers.


### Dependencies

External dependencies are managed through Bazel bzlmod in `MODULE.bazel`.
Current notable dependencies include:

- Bazel `rules_cc`, `rules_go`, and `rules_foreign_cc`.
- GoogleTest, Boot_ut, Abseil, protobuf, gRPC.
- Boost.Asio, Boost.Beast, Boost.System, and Boost.Iostreams.
- mbedTLS, BoringSSL.
- Comparison tests only: glog, spdlog
- obsolete or unused: gflags, Google Benchmark, gperftools, RapidJSON, yaml-cpp.


### Useful Entry Points

- `docs/build.md` — additional build notes and custom Bazel rule overview.
- `docs/c_c++_coding_conventions.md` — formatting, naming, and style guide.
- `docs/c++_in_linux_kernel.md` — notes on C++ in Linux kernel environments.
- `docs/test_kernel.md` — kernel test workflow notes.
- `mul/base/BUILD.bazel` — many examples of project Bazel target conventions.
- `third_party/sanity/` — examples for validating external dependency setup.


### Compiler & OS

Code is expected to work on Linux and other major *ix systems, and on Windows & MacOS. However, while the initial code was tested in all 3 systems when developed many years ago, the present code is only being tested in Linux, using gcc & clang (version 15 & version 21, respectively, at this time).

Much of the C++ code has been "upgraded" to C++20 -- C++ concept is used extensively, and in places wherever applicable range based iteration is used in lieu of the old iterator style (or custom adapters -- removed as a result). Compile-time programming based on C++20 constexpr is also used quite a bit, and std::format is coming into use as compiler support has become available. One C++20 feature I wish to use but not yet is module.

#### Requirements

- C++20, C11
- gcc 15 or above, clang 21 or above
- bazel 9
