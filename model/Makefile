CC      ?= gcc
# never -ffast-math
CFLAGS ?= -O2 -g -std=c11 -Wall -Wextra -Wshadow -fPIC
# make -C model clean && make -C model test SAN="-fsanitize=address,undefined"
SAN    ?=
CFLAGS += -D_DEFAULT_SOURCE -Iinclude
SRC := src/fixed.c src/sfloat.c src/rsqrt.c src/pair.c src/predict.c src/force_block.c
OBJ := $(SRC:.c=.o)
HDR := $(wildcard include/*.h)

TESTS    := fixed sfloat rsqrt force
TEST_BIN := $(addprefix tests/test_,$(TESTS))

.PHONY: all test clean $(addprefix test-,$(TESTS))
all: libnbmodel.a libnbmodel.so

libnbmodel.a: $(OBJ)
	ar rcs $@ $^

libnbmodel.so: $(OBJ)
	$(CC) $(SAN) -shared -o $@ $^ -lm

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) $(SAN) -c -o $@ $<

tests/test_%: tests/test_%.c tests/check.h libnbmodel.a
	$(CC) $(CFLAGS) $(SAN) -o $@ $< libnbmodel.a -lm

# make -C model test          all
# make -C model test-sfloat   only one
test: $(TEST_BIN)
	@fail=0; for t in $(TESTS); do \
	  echo "=== $$t"; ./tests/test_$$t || fail=$$((fail+1)); \
	done; echo; \
	if [ $$fail -eq 0 ]; then echo "all model tests pass"; \
	else echo "$$fail test(s) fail"; exit 1; fi

$(addprefix test-,$(TESTS)): test-%: tests/test_%
	./tests/test_$*

clean:
	rm -f $(OBJ) libnbmodel.a libnbmodel.so $(TEST_BIN)