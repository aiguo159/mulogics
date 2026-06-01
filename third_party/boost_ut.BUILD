# BUILD file for Boost.ut (μt) - Modern C++ Unit Testing Framework
# https://github.com/boost-ext/ut
#
# Boost.ut is a single-header, macro-free unit testing framework for C++20/23.

load("@rules_cc//cc:defs.bzl", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "ut",
    hdrs = ["include/boost/ut.hpp"],
    includes = ["include"],
    # Boost.ut requires C++20 or later
    copts = ["-std=c++20"],
)
