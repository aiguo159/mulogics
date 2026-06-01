THIS_DIR:=$(shell dirname $(realpath $(lastword $(MAKEFILE_LIST))))
include ${THIS_DIR}/../../../../bld/kernel/knl_cpp.mk

BASE_LSRC := ../../../base
BASE_KSRC := ../../kernel
THIS_TSRC := ../knl_cpp

EXTRA_CFLAGS += -fno-pic -I${MUX_ROOT}/mul/base/  \
	-DMUL_KPP_FINI_BUG_WORKAROUND

EXTRA_CPPFLAGS += -fno-pic -I${MUX_ROOT}/mul/base/

obj-m += t_kpp.o
t_kpp-objs := ${THIS_TSRC}/t_p.o  \
	${THIS_TSRC}/sx.cpp.o  \
	$(BASE_LSRC)/buf_printf.o  \
	$(BASE_LSRC)/passert.o  \
	$(BASE_LSRC)/printf_fn.o  \
	$(BASE_KSRC)/mod_utils.o  \
	$(BASE_KSRC)/constructor.o \
	$(BASE_KSRC)/kmalloc.o  \
	$(BASE_KSRC)/kpp_support.o  \
	$(BASE_KSRC)/kpp_rt.cpp.o  \
	../../stdc++/mutex.o
	
all:
	make VERBOSE=1 -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) clean
	rm -f ${THIS_TSRC}/*.o ${THIS_TSRC}/.*.cmd  \
		$(BASE_KSRC)/*.o $(BASE_KSRC)/.*.cmd  \
		$(BASE_LSRC)/*.o $(BASE_LSRC)/.*.cmd  \
		../../stdc++/*.o  \
		../../stdc++/.*.cmd  \
		|| true

