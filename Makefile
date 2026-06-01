myAbsPath := $(realpath $(lastword $(MAKEFILE_LIST)))
muxSrcRoot := $(abspath $(dir $(myAbsPath)))

# gcc optimized
optBldRoot = $(abspath ${muxSrcRoot}/../mux-bld-opt/)
# gcc debug
dbgBldRoot = $(abspath ${muxSrcRoot}/../mux-bld-dbg/)
# clang optimized
clangOptRoot = $(abspath ${muxSrcRoot}/../mux-bld-clo/)
# kernel test -- optimized
knlOptRoot = $(abspath ${muxSrcRoot}/../mux-knl-opt/)
# kernel test -- debug
knlDbgRoot = $(abspath ${muxSrcRoot}/../mux-knl-dbg/)
# generated doxygen docs
genDocRoot = $(abspath ${muxSrcRoot}/../mux-doc-gen/)

bazelTestQuietOpts = --noshow_progress --noshow_loading_progress  \
		--test_output=errors --test_summary=short_uncached

$(info src root dir: ${muxSrcRoot})
$(info gcc-opt dir: ${optBldRoot})
$(info gcc-dbg dir: ${dbgBldRoot})
$(info clang-opt dir: ${clangOptRoot})
$(info knl-opt dir: ${knlOptRoot})
$(info knl-dbg dir: ${knlDbgRoot})
$(info gen-docs dir: ${genDocRoot})

.PHONY: docs help opt dbg clo test-opt test-dbg test-clo all-tests  \
		compile-cmds clean knl-clean cleanall deepclean
.DEFAULT_GOAL := help

docs:
	cd ${muxSrcRoot}/bld/dox/; ./bld_docs.sh

opt:
	cd ${optBldRoot};date;  \
		bazel build --config=opt ...; date

dbg:
	cd ${dbgBldRoot};date;  \
		bazel build --config=dbg ...; date

clo:
	cd ${clangOptRoot};date;  \
		bazel build --config=opt ...; date

test-opt:
	cd ${optBldRoot};date;  \
		bazel test ${bazelTestQuietOpts} --config=opt //...; date

test-dbg:
	cd ${dbgBldRoot};date;  \
		bazel test ${bazelTestQuietOpts} --config=dbg //...; date

test-clo:
	cd ${clangOptRoot};date;  \
		bazel test ${bazelTestQuietOpts} --config=opt //...; date

compile-cmds:
	cd ${clangOptRoot};date;  \
		log=${clangOptRoot}/refresh_compile_commands.log;  \
		bazel run --noshow_progress --noshow_loading_progress  \
			--ui_event_filters=-info,-warning,-stdout,-stderr  \
			//:refresh_compile_commands -- --config=opt > $$log 2>&1  \
			|| { tail -80 $$log; exit 1; };  \
		date;  \
		cd ${muxSrcRoot}/; ln -sf ../mux-bld-clo/compile_commands.json

KNL_OPT_DIRS = hello exp t_base constructor opt knl_cpp kpp.opt
knl-opt:
	if [ ! -d ${knlOptRoot} ]; then  \
		echo "mkdir ${knlOptRoot}"; mkdir ${knlOptRoot};  \
	fi
	rsync -a --progress ${muxSrcRoot}/* ${knlOptRoot}
	rm -rf ${knlOptRoot}/asm-gen-inc/
	mkdir ${knlOptRoot}/asm-gen-inc
	ln -s /usr/src/linux-headers-$(shell uname -r)/include/asm-generic/  \
		${knlOptRoot}/asm-gen-inc/asm
	#cd ${knlOptRoot}/mul/linux/test_kernel/opt/; make
	#cd ${knlOptRoot}/mul/linux/test_kernel/knl_cpp/; make
	$(foreach DIR, $(KNL_OPT_DIRS),  \
		cd ${knlOptRoot}/mul/linux/test_kernel/$(DIR);  \
		echo ""; echo "building in $(DIR)";  \
		make || exit $$?; echo "done with $(DIR)";)

KNL_DBG_DIRS = t_base.dbg dbg knl_cpp.dbg kpp.dbg
knl-dbg:
	if [ ! -d ${knlDbgRoot} ]; then  \
		echo "mkdir ${knlDbgRoot}"; mkdir ${knlDbgRoot};  \
	fi
	rsync -a --progress ${muxSrcRoot}/* ${knlDbgRoot}
	#cd ${knlDbgRoot}/mul/linux/test_kernel/dbg/; make
	$(foreach DIR, $(KNL_DBG_DIRS),  \
		cd ${knlDbgRoot}/mul/linux/test_kernel/$(DIR);  \
		echo ""; echo "building in $(DIR)";  \
		make || exit $$?; echo "done with $(DIR)";)

all: opt dbg clo compile-cmds

all-tests: test-opt test-dbg test-clo

knl: knl-opt knl-dbg

_all: docs all all-tests

clean:
	cd ${optBldRoot}; bazel clean; cd ${dbgBldRoot}; bazel clean

knl-clean:
	$(foreach DIR, $(KNL_OPT_DIRS),  \
		cd ${knlOptRoot}/mul/linux/test_kernel/$(DIR);  \
		echo ""; echo "cleaning in $(DIR)"; make clean;)
	$(foreach DIR, $(KNL_DBG_DIRS),  \
		cd ${knlDbgRoot}/mul/linux/test_kernel/$(DIR);  \
		echo ""; echo "cleaning in $(DIR)"; make clean;)

cleanall: clean knl-clean
	rm -rf ${genDocRoot}/*

deepclean: cleanall
	rm -rf ${knlOptRoot} ${knlDbgRoot}
	cd ${optBldRoot}; bazel clean --expunge
	cd ${dbgBldRoot}; bazel clean --expunge

define MUL_MKFILE_HELP

Makefile instructions:
make [ help | docs | opt | dbg | clo | test-opt | test-dbg | test-clo |  \
		all-tests | knl-opt | knl-dbg | all | _all | clean | knl-clean |  \
		cleanall | deepclean ]
	help: print help message (this)
	docs: build code documentation, which goes to "../mux-doc-gen/doxygen/mux/"
	opt: all targets with opt(imization) config (gcc)
	dbg: all targets with debug config (gcc)
	clo: all targets with opt(imization) config (clang)
	test-opt: test all targets with opt(imization) config (gcc)
	test-dbg: test all targets with debug config (gcc)
	test-clo: test all targets with opt(imization) config (clang)
	all-tests: run test-opt, test-dbg and test-clo
	compile-cmds: build 'compile_commands.json' file to be used by clang(d)
	knl-opt: all Linux kernel targets with opt(imization) config
	knl-dbg: all Linux kernel targets with debug config
	all: opt and dbg targets
	knl: knl-opt and knl-dbg targets
	_all: docs, opt and dbg targets, knl-opt and knl-dbg targets
	clean: clean opt and dbg targets
	knl-clean: clean knl-opt and knl-dbg targets
	cleanall: clean and knl-clean, clean generated docs
	deepclean: clean everything including bazel cache
endef

export MUL_MKFILE_HELP
help:
	@echo "$$MUL_MKFILE_HELP"
