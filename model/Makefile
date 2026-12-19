CC      ?= gcc
# never -ffast-math
CFLAGS ?= -O2 -g -std=c11 -Wall -Wextra -Wshadow -fPIC
CFLAGS += -Iinclude
SRC := src/fixed.c src/sfloat.c src/rsqrt.c src/pair.c src/predict.c src/force_block.c
OBJ := $(SRC:.c=.o)

.PHONY: all test clean
all: libnbmodel.a libnbmodel.so

libnbmodel.a: $(OBJ)
	ar rcs $@ $^

libnbmodel.so: $(OBJ)
	$(CC) -shared -o $@ $^ -lm

%.o: %.c include/nbm.h include/nbm_formats.h
	$(CC) $(CFLAGS) -c -o $@ $<

tests/test_rsqrt_exhaustive: tests/test_rsqrt_exhaustive.c libnbmodel.a
	$(CC) $(CFLAGS) -o $@ $< libnbmodel.a -lm

test: tests/test_rsqrt_exhaustive
	./tests/test_rsqrt_exhaustive

clean:
	rm -f $(OBJ) libnbmodel.a libnbmodel.so tests/test_rsqrt_exhaustive
