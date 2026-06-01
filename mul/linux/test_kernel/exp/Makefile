THIS_DIR:=$(shell dirname $(realpath $(lastword $(MAKEFILE_LIST))))

EXTRA_CFLAGS += -std=gnu11 -Wno-declaration-after-statement  \
		-I${THIS_DIR}/../../../../

obj-m += km_exp.o

all:
	make VERBOSE=1 -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) modules
clean:
	make -C /lib/modules/$(shell uname -r)/build/ M=$(PWD) clean
