CC      ?= gcc
GIT_HASH := $(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)
# never -ffast-math
CFLAGS  ?= -O2 -g -std=c11 -Wall -Wextra -Wshadow
# make -C ref clean && make -C ref test SAN="-fsanitize=address,undefined"
SAN     ?=
CFLAGS  += -D_DEFAULT_SOURCE -Iinclude -I../model/include -DGIT_HASH=\"$(GIT_HASH)\"
LIB_SRC := src/hermite.c src/blockstep.c src/integrator.c src/ic_plummer.c src/ic_imf.c \
           src/diag.c src/external.c src/units.c src/backend.c
LIB_OBJ := $(LIB_SRC:.c=.o)
HDR     := include/nbody.h include/external.h include/units.h

# tests at the beginning of the project
TESTS   := blockstep kepler figure8 plummer cluster units imf external
TEST_BIN := $(addprefix tests/test_,$(TESTS))

.PHONY: all clean test $(addprefix test-,$(TESTS))
all: nbody

nbody: src/main.o libref.a ../model/libnbmodel.a
	$(CC) $(SAN) -o $@ src/main.o libref.a ../model/libnbmodel.a -lm

libref.a: $(LIB_OBJ)
	ar rcs $@ $^

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) $(SAN) -c -o $@ $<

tests/test_%: tests/test_%.c tests/check.h libref.a ../model/libnbmodel.a
	$(CC) $(CFLAGS) $(SAN) -o $@ $< libref.a ../model/libnbmodel.a -lm

# make test
# make test-kepler
test: $(TEST_BIN)
	@fail=0; for t in $(TESTS); do \
	  echo "=== $$t"; ./tests/test_$$t || fail=$$((fail+1)); \
	done; echo; \
	if [ $$fail -eq 0 ]; then echo "all beginner tests pass"; \
	else echo "$$fail test(a) pada"; exit 1; fi

$(addprefix test-,$(TESTS)): test-%: tests/test_%
	./tests/test_$*

clean:
	rm -f src/*.o libref.a nbody $(TEST_BIN)


.PHONY: test-model
test-model: tests/test_model
	./tests/test_model