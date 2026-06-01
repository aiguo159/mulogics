# Statically linked targets for C/C++
#
# IMPORTANT: Full static linking (-static) is broken with modern glibc (2.34+)
# due to SystemTap probe notes in ____longjmp_chk.o and ifunc resolvers in
# libm.a that require _dl_x86_cpu_features from ld.so.
#
# As a result, cc_binary_fst() and cc_binary_hst() are now equivalent - both
# use partial static linking (statically link libgcc/libstdc++, dynamically
# link glibc). For true fully-static binaries, use musl libc toolchain instead
# (future).

# Re-export native cc rules for Bazel 8+ compatibility
load("@rules_cc//cc:defs.bzl",
    _cc_binary = "cc_binary",
    _cc_library = "cc_library",
    _cc_test = "cc_test",
)
cc_binary = _cc_binary
cc_library = _cc_library
cc_test = _cc_test

# GCC: partial static linking (libgcc + libstdc++ static, glibc dynamic)
# HST and FST are identical due to glibc static linking limitations
_CC_HST_LINKOPTS_GCC = ["-static-libgcc", "-l:libstdc++.a", "-lm"]
_CC_FST_LINKOPTS_GCC = ["-static-libgcc", "-l:libstdc++.a", "-lm"]

# Clang with libc++: -stdlib=libc++ is set in bazelrc.clang
_CC_HST_LINKOPTS_CLANG = ["-lm"]
_CC_FST_LINKOPTS_CLANG = ["-lm"]

# Select linkopts based on compiler
_CC_HST_LINKOPTS = select({
    "//bld/bazel:compiler_clang": _CC_HST_LINKOPTS_CLANG,
    "//conditions:default": _CC_HST_LINKOPTS_GCC,
})
_CC_FST_LINKOPTS = select({
    "//bld/bazel:compiler_clang": _CC_FST_LINKOPTS_CLANG,
    "//conditions:default": _CC_FST_LINKOPTS_GCC,
})

_GOOGLETEST_DEPS = ["@googletest//:gtest", "@googletest//:gtest_main",]

def cc_binary_fst(**kwargs) :
    kwargs["linkopts"] = kwargs.get("linkopts", []) + _CC_FST_LINKOPTS
    kwargs["linkstatic"] = True
    _cc_binary(**kwargs)

def cc_binary_hst(**kwargs) :
    kwargs["linkopts"] = kwargs.get("linkopts", []) + _CC_HST_LINKOPTS
    kwargs["linkstatic"] = True
    _cc_binary(**kwargs)

def cc_gtest(**kwargs) :
    if "deps" in kwargs :
        kwargs["deps"].extend(_GOOGLETEST_DEPS)
    else :
        kwargs["deps"] = _GOOGLETEST_DEPS
    _cc_test(**kwargs)

def cc_gtest_hst(**kwargs) :
    kwargs["deps"] = kwargs.get("deps", []) + _GOOGLETEST_DEPS
    kwargs["linkopts"] = kwargs.get("linkopts", []) + _CC_HST_LINKOPTS
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)

def cc_test_fst(**kwargs) :
    kwargs["linkopts"] = kwargs.get("linkopts", []) + _CC_FST_LINKOPTS
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)

def cc_test_hst(**kwargs) :
    kwargs["linkopts"] = kwargs.get("linkopts", []) + _CC_HST_LINKOPTS
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)

def cc_munit(**kwargs) :
    if "deps" in kwargs :
        kwargs["deps"].append ("//mul/base:unit_main")
    else :
        kwargs["deps"] = ["//mul/base:unit_main"]
    _cc_test(**kwargs)

def cc_munit_fst(**kwargs) :
    kwargs["linkopts"] = kwargs.get("linkopts", []) + _CC_FST_LINKOPTS
    kwargs["linkstatic"] = True
    cc_munit(**kwargs)

def cc_munit_hst(**kwargs) :
    kwargs["linkopts"] = kwargs.get("linkopts", []) + _CC_HST_LINKOPTS
    kwargs["linkstatic"] = True
    cc_munit(**kwargs)

def cc_binary_2t(**kwargs) :
    _cc_binary(**kwargs)
    name_orig = kwargs["name"]
    kwargs["name"] = name_orig + "_hst"
    kwargs["linkstatic"] = True
    cc_binary_hst(**kwargs)

def cc_test_2t(**kwargs) :
    _cc_test(**kwargs)
    name_orig = kwargs["name"]
    linkopts_base = kwargs.get("linkopts", [])
    linkopts_fst = linkopts_base + _CC_FST_LINKOPTS
    linkopts_hst = linkopts_base + _CC_HST_LINKOPTS
    kwargs["name"] = name_orig + "_hst"
    kwargs["linkopts"] = linkopts_hst
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)

def cc_gtest_2t(**kwargs) :
    kwargs["deps"] = kwargs.get("deps", []) + _GOOGLETEST_DEPS
    _cc_test(**kwargs)
    linkopts_hst = kwargs.get("linkopts", []) + _CC_HST_LINKOPTS
    kwargs["name"] = kwargs["name"] + "_hst"
    kwargs["linkopts"] = linkopts_hst
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)

def cc_munit_2t(**kwargs) :
    cc_munit(**kwargs)
    name_orig = kwargs["name"]
    linkopts_base = kwargs.get("linkopts", [])
    linkopts_fst = linkopts_base + _CC_FST_LINKOPTS
    linkopts_hst = linkopts_base + _CC_HST_LINKOPTS
    kwargs["name"] = name_orig + "_hst"
    kwargs["linkopts"] = linkopts_hst
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)

# For reasons above, we can't have full-static builds for now,
# so the XX_3t targets are just aliases of the XX_2t ones.

cc_binary_3t = cc_binary_2t
cc_test_3t = cc_test_2t
cc_gtest_3t = cc_gtest_2t
cc_munit_3t = cc_munit_2t

"""
def cc_binary_3t(**kwargs) :
    _cc_binary(**kwargs)
    name_orig = kwargs["name"]
    linkopts_fst = kwargs.get("linkopts", []) + _CC_FST_LINKOPTS
    kwargs["name"] = name_orig + "_hst"
    kwargs["linkstatic"] = True
    cc_binary_hst(**kwargs)
    kwargs["name"] = name_orig + "_fst"
    kwargs["linkopts"] = linkopts_fst
    _cc_binary(**kwargs)

def cc_test_3t(**kwargs) :
    _cc_test(**kwargs)
    name_orig = kwargs["name"]
    linkopts_base = kwargs.get("linkopts", [])
    linkopts_fst = linkopts_base + _CC_FST_LINKOPTS
    linkopts_hst = linkopts_base + _CC_HST_LINKOPTS
    kwargs["name"] = name_orig + "_hst"
    kwargs["linkopts"] = linkopts_hst
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)
    kwargs["name"] = name_orig + "_fst"
    kwargs["linkopts"] = linkopts_fst
    _cc_test(**kwargs)

def cc_gtest_3t(**kwargs) :
    kwargs["deps"] = kwargs.get("deps", []) + _GOOGLETEST_DEPS
    _cc_test(**kwargs)
    name_orig = kwargs["name"]
    linkopts_base = kwargs.get("linkopts", [])
    linkopts_fst = linkopts_base + _CC_FST_LINKOPTS
    linkopts_hst = linkopts_base + _CC_HST_LINKOPTS
    kwargs["name"] = name_orig + "_hst"
    kwargs["linkopts"] = linkopts_hst
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)
    kwargs["name"] = name_orig + "_fst"
    kwargs["linkopts"] = linkopts_fst
    _cc_test(**kwargs)

def cc_munit_3t(**kwargs) :
    cc_munit(**kwargs)
    name_orig = kwargs["name"]
    linkopts_base = kwargs.get("linkopts", [])
    linkopts_fst = linkopts_base + _CC_FST_LINKOPTS
    linkopts_hst = linkopts_base + _CC_HST_LINKOPTS
    kwargs["name"] = name_orig + "_hst"
    kwargs["linkopts"] = linkopts_hst
    kwargs["linkstatic"] = True
    _cc_test(**kwargs)
    kwargs["name"] = name_orig + "_fst"
    kwargs["linkopts"] = linkopts_fst
    _cc_test(**kwargs)
"""
