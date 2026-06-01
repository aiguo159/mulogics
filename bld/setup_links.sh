muxList=(
	"bazelrc.clang"
	"bazelrc.common"
	"bazelrc.gcc"
	"bazelrc.msvc"
	"BUILD.bazel"
	"hello_world.c"
	"hello_world.cpp"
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

function mk_dir_links()
{
	muxSrc=$2
	bldDir=$1
	if [ ! -d "$bldDir" ]; then
		echo "mkdir $bldDir"
		mkdir "$bldDir"
	fi
	cd "$bldDir"
	echo "creating links under $bldDir"

	for ent in ${muxList[@]}; do
		if [ ! -L $ent ]; then ln -s "$muxSrc/$ent"; fi
		#if [ ! -L $ent ]; then echo $ent; fi
	done
	if [ ! -L .bazelrc ]; then ln -s bazelrc.gcc .bazelrc; fi

	cd ..
}

function mk_inc_links()
{
	cd "$1"
	mkdir -p mux_3p_inc/include
	cd mux_3p_inc/include
	ln -s "$1/mux-bld-opt/bazel-mux-bld-opt/external/com_google_absl/absl"
	ln -s "$1/mux-bld-opt/bazel-mux-bld-opt/external"
	ln -s "$1/mux-bld-opt/bazel-mux-bld-opt/external/com_github_grpc_grpc/include/grpcpp"
}
