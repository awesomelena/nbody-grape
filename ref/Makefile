CC ?= gcc
GIT_HASH := $(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)
# never -ffast-math
CFLAGS ?= -O2 -g -std=c11 -Wall -Wextra -Wshadow
CFLAGS += -Iinclude -I../model/include -DGIT_HASH=\"$(GIT_HASH)\"
SRC := src/main.c src/hermite.c src/blockstep.c src/ic_plummer.c src/diag.c src/backend.c
OBJ := $(SRC:.c=.o)

.PHONY: all clean
all: nbody

nbody: $(OBJ) ../model/libnbmodel.a
	$(CC) -o $@ $(OBJ) ../model/libnbmodel.a -lm

%.o: %.c include/nbody.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJ) nbody
