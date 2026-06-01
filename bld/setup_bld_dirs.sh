#!/usr/bin/env bash
myself=`realpath -s "$0"`
myPath=`dirname "$myself"`
cd "$myPath/.."
muxSrc=`pwd`
echo "mux source directory is $muxSrc"
cd ..
mkdir mux-doc-gen

muxList=(
	"bazelrc.clang"
	"bazelrc.common"
	"bazelrc.gcc"
	"bazelrc.msvc"
	"BUILD.bazel"
	"Makefile"
	"MODULE.bazel"
	"readme.md"
	"WORKSPACE"
#
	"bld"
	"docs"
	"boost"
#	"mua"
	"mul"
	"mxp"
	"playground"
	"test"
	"third_party"
)

source "$muxSrc/bld/setup_links.sh"

echo $myPath
echo $PWD

# optimized build, gcc
mk_dir_links "mux-bld-opt" "$muxSrc"
# debug build, gcc
mk_dir_links "mux-bld-dbg" "$muxSrc"
# optimized build, clang
mk_dir_links "mux-bld-clo" "$muxSrc"
cd "mux-bld-clo"; rm .bazelrc; ln -s bazelrc.clang .bazelrc

#mk_dir_links "mux-eclipse" "$muxSrc"
