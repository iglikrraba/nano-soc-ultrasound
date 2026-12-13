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

TESTS := test_core1_gic test_mmu_core1 test_core1_tick test_wall_tracker \
	 test_bank_select

.PHONY: all check clean
all: check

test_core1_gic: test_core1_gic.c ../core1_gic.c ../core1_gic.h
	$(CC) $(CFLAGS) -o $@ test_core1_gic.c ../core1_gic.c $(LDFLAGS)

test_mmu_core1: test_mmu_core1.c ../mmu_core1.c ../mmu_core1.h
	$(CC) $(CFLAGS) -o $@ test_mmu_core1.c ../mmu_core1.c $(LDFLAGS)

# Only the pure half of core1_tick.c is called (the hi/lo/hi retry and the
# ticks->us conversion); the MMIO and system-register half is never reached, so
# the same .c the target links builds and runs on the host.
test_core1_tick: test_core1_tick.c ../core1_tick.c ../core1_tick.h
	$(CC) $(CFLAGS) -o $@ test_core1_tick.c ../core1_tick.c $(LDFLAGS)

# The tracker is built from the same .c the target links. No cross toolchain,
# no board, no dataset: the cardiac cycle is synthesised in Q28.4.
test_wall_tracker: test_wall_tracker.c ../wall_tracker.c ../wall_tracker.h \
		../core1_tick.h ../../include/us_display_proto.h
	$(CC) $(CFLAGS) -Wfloat-equal -Wdouble-promotion -Wfloat-conversion \
		-o $@ test_wall_tracker.c ../wall_tracker.c $(LDFLAGS)

# The accumulator bank Core 1 reads, and the FRAME_SEQ wrap (ADR-0003 A2/C2).
# Header-only: it pins US_BANK_OF_COMPLETED_FRAME, US_ACC_BANK_OFFSET and the
# pool layout both Core 1 and the driver compile against.
test_bank_select: test_bank_select.c ../../include/us_csr_map.h
	$(CC) $(CFLAGS) -o $@ test_bank_select.c $(LDFLAGS)

check: $(TESTS)
	@set -e; for t in $(TESTS); do echo "== $$t"; ./$$t; done

clean:
	rm -f $(TESTS)
