"""Module extensions for non-BCR dependencies."""

load("@bazel_tools//tools/build_defs/repo:http.bzl", "http_archive")
load("@bazel_tools//tools/build_defs/repo:git.bzl", "new_git_repository")

def _non_bcr_deps_impl(ctx):
    """ Not used for now
    # cpplint from google style guide
    new_git_repository(
        name = "google_styleguide",
        build_file = "@//third_party:google_styleguide.BUILD",
        commit = "159b4c81bbca97a9ca00f1195a37174388398a67",
        remote = "https://github.com/google/styleguide.git",
    )

    # CivetWeb (web server)
    # Note: Update the URL to a public URL if file:// doesn't work
    http_archive(
        name = "civetweb",
        build_file = "@//third_party:civetweb.BUILD",
        sha256 = "e6958f005aa01b02645bd3ff9760dd085e83d30530cdd97b584632419195bea5",
        strip_prefix = "civetweb-1.10",
        urls = ["https://github.com/civetweb/civetweb/archive/v1.10.tar.gz"],
    )
    """

    # Boost.ut (μt) - Modern C++ Unit Testing Framework
    # https://github.com/boost-ext/ut
    http_archive(
        name = "boost_ut",
        build_file = "@//third_party:boost_ut.BUILD",
        sha256 = "1c9c35c039ad3a9795a278447db6da0a4ec1a1d223bf7d64687ad28f673b7ae8",
        strip_prefix = "ut-2.1.0",
        urls = ["https://github.com/boost-ext/ut/archive/refs/tags/v2.1.0.tar.gz"],
    )

non_bcr_deps = module_extension(
    implementation = _non_bcr_deps_impl,
)