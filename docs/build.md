## Build

### Howto

**Step up out-of-tree build dirs**: run `./bld/setup_bld_dirs.sh`.

**Generate doxygen docs**: run `./bld/dox/bld_docs.sh`

### Custom Target Types

In file "//bld/bazel/defs.bzl", the following target types are defined: "cc_binary_hst",  "cc_binary_3t", "cc_munit", "cc_munit_hst", "cc_munit_3t", "cc_gtest", "cc_gtest_hst".

#### Static-link Bazel Targets

The following targets are defined to do static linking: cc_binary_hst, cc_munit_hst, cc_gtest_hst; vs the bazel (default) non-static counterparts cc_binary, cc_test.

#### To Use

- Add the following line at the beginning of bazel build file: load("//bld/bazel:defs.bzl", "cc_binary_hst", "cc_binary_3t", "cc_test_hst", "cc_munit", "cc_munit_fst",  "cc_munit_3t",
- In lie of cc_binary, cc_test, one may use "cc_munit", "cc_munit_hst", "cc_binary_hst",  "cc_binary_3t", instead.
