# SPDX-License-Identifier: GPL-2.0-only
#
# Host unit tests for the Core 1 support code. These build the *same* .c files
# the target uses, against fake register files and caller-supplied memory, so
# the GIC and MMU invariants can be checked without a cross toolchain.
#
#   make            build and run every test
#   make clean
CC      ?= cc
CFLAGS  := -std=gnu11 -O2 -Wall -Wextra -Werror -I.. -I../../include
LDFLAGS :=

TESTS := test_core1_gic test_mmu_core1

.PHONY: all check clean
all: check

test_core1_gic: test_core1_gic.c ../core1_gic.c ../core1_gic.h
	$(CC) $(CFLAGS) -o $@ test_core1_gic.c ../core1_gic.c $(LDFLAGS)

test_mmu_core1: test_mmu_core1.c ../mmu_core1.c ../mmu_core1.h
	$(CC) $(CFLAGS) -o $@ test_mmu_core1.c ../mmu_core1.c $(LDFLAGS)

check: $(TESTS)
	@set -e; for t in $(TESTS); do echo "== $$t"; ./$$t; done

clean:
	rm -f $(TESTS)
