CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
LDLIBS  += -lm
PYTHON  ?= python3

MODEL   := src/circuit.c
HEADERS := src/circuit.h

.PHONY: all test check clean
all: test_circuit

test_circuit: $(MODEL) tests/test_circuit.c $(HEADERS) tests/check.h
	$(CC) $(CFLAGS) -o $@ $(MODEL) tests/test_circuit.c $(LDLIBS)

# Unit tests of the models against theory.
test: test_circuit
	./test_circuit

# Build and tests.
check: all test

clean:
	rm -f test_circuit theory_figs
