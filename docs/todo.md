
- mua/: MU-logics' Applications (?)


## What Is Here

- **Base utilities**: common definitions, assertions, constructors, unit-test
  support, atomics, error handling, logging, allocator observers, and core data
  helpers.
- **C/C++ integration**: facilities for mixing C and C++ code, including
  constructor handling and C-compatible headers.
- **Kernel-oriented experiments**: compatibility layers and tests for using C++
  techniques in Linux-kernel-like builds.
- **Networking and messaging**: Boost.Asio/Beast wrappers, TLS integration,
  HTTP client components, and gRPC/protobuf experiments.
- **Data structures and algorithms**: reusable containers and algorithmic
  building blocks under `mul/dsa/` and related directories.
- **Third-party validation**: Bazel build files and sanity tests for external
  dependencies.


## Development Tips

- Prefer focused Bazel tests while iterating, then run broader tests before
  handing off larger changes.
- Add `*_unit.cpp` tests for new base-library behavior unless a different test
  framework is clearly more appropriate.
- When working on allocator- or error-related code, include tests for ownership,
  allocation failure, and lifetime behavior where practical.
- For manually inspected behavior or debugging, use `*_sanity.cpp` programs
  rather than adding ad-hoc checks in the unit tests.


TODO: anyway to load the custom build in WORSPACE file once and all targets will be available in all build files? Does bazel support this?
