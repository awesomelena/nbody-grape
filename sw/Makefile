CC      ?= gcc
CFLAGS  ?= -O2 -g -std=c11 -Wall -Wextra
CFLAGS  += -D_DEFAULT_SOURCE -DNB_HAVE_HW -I../ref/include -I../model/include -Iinclude -Idrv
REF     := ../ref/src/main.c ../ref/src/hermite.c ../ref/src/blockstep.c \
           ../ref/src/integrator.c ../ref/src/ic_plummer.c ../ref/src/ic_imf.c \
           ../ref/src/diag.c ../ref/src/external.c ../ref/src/units.c ../ref/src/backend.c
SRC     := $(REF) host/backend_hw.c drv/nbhw.c

.PHONY: all clean
all: nbody_hw

nbody_hw: $(SRC) ../model/libnbmodel.a
	$(CC) $(CFLAGS) -o $@ $(SRC) ../model/libnbmodel.a -lm

clean:
	rm -f nbody_hw