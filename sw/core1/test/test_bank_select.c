/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * test_bank_select.c - the accumulator bank Core 1 reads, and the FRAME_SEQ
 * wrap.
 *
 * Core 1 reads the compounded image immediately after FRAME_DONE, while the
 * fabric is already compounding the next frame into the other bank (ADR-0003
 * amendment 2026-12-12, A2).  Two things have to be right for that to be safe,
 * and both are pure integer arithmetic:
 *
 *   1. the bank is US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ) = (FRAME_SEQ - 1) & 1,
 *      not FRAME_SEQ & 1 — FRAME_SEQ counts *completed* frames, so it is one
 *      ahead of the frame whose pixels and accumulator are in the pool
 *      (defect C2, amendment 2026-11-24);
 *   2. it stays right across the 65535 -> 0 wrap, where the register reads 0
 *      (indistinguishable from "nothing completed") and the frame that just
 *      landed is index 65535, i.e. bank 1.
 *
 * The host test links no target code: it pins the shared-header macros the
 * firmware and the driver both compile against.
 */
#include <stdio.h>
#include <stdint.h>

#include "us_csr_map.h"

static int failures;

#define CHECK(cond)                                                          \
	do {                                                                 \
		if (!(cond)) {                                               \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++;                                          \
		}                                                            \
	} while (0)

int main(void)
{
	uint32_t seq;

	printf("== test_bank_select\n");

	/* Steady state: after frame 0 completes, FRAME_SEQ reads 1 and the
	 * image is in bank 0.  After frame 1, FRAME_SEQ 2 -> bank 1. */
	CHECK(US_BANK_OF_COMPLETED_FRAME(1u) == 0u);
	CHECK(US_BANK_OF_COMPLETED_FRAME(2u) == 1u);
	CHECK(US_BANK_OF_COMPLETED_FRAME(3u) == 0u);

	/* The wrap.  65535 completed frames means the frame with index 65534 is
	 * in bank 0; the next completion makes FRAME_SEQ read 0 (the counter is
	 * 16 bits) and that frame has index 65535 -> bank 1.  Returning 1 for
	 * FRAME_SEQ == 0 is what makes the wrap safe: it is the bank of the
	 * frame that just landed, and it is the *other* bank from the one the
	 * fabric is about to write (US_BANK_FROM_FRAME_SEQ(0) == 0). */
	CHECK(US_BANK_OF_COMPLETED_FRAME(65535u) == 0u);
	CHECK(US_BANK_OF_COMPLETED_FRAME(0u) == 1u);
	CHECK(US_BANK_OF_COMPLETED_FRAME(1u) == 0u);

	/* Undefined subtraction must not be signed: 0u - 1u is 0xFFFFFFFF and
	 * & 1 gives 1.  A signed int here would be -1 & 1, which happens to be
	 * 1 too but is implementation-defined; the macro's `u` is the contract. */
	CHECK(((uint32_t)US_BANK_OF_COMPLETED_FRAME(0u)) == 1u);
	CHECK((US_BANK_OF_COMPLETED_FRAME(0u) - 1u) == 0u);   /* unsigned, no wrap */

	/* The two mappings are always different banks: the consumer's and the
	 * one the fabric is about to write.  This is the C2 invariant. */
	for (seq = 0u; seq < 8u; seq++) {
		CHECK(US_BANK_OF_COMPLETED_FRAME(seq) !=
		      US_BANK_FROM_FRAME_SEQ(seq));
	}
	CHECK(US_BANK_OF_COMPLETED_FRAME(65535u) !=
	      US_BANK_FROM_FRAME_SEQ(65535u));
	CHECK(US_BANK_OF_COMPLETED_FRAME(0u) != US_BANK_FROM_FRAME_SEQ(0u));

	/* The bank offsets the firmware adds to CORE1_ACC0.  Bank 0 is the base,
	 * bank 1 is the documented distance between ACC0 and ACC1 — which is
	 * NOT the 0xC0000 size of one bank: ACC1 sits after the pixel banks and
	 * the Core 1 tables, and adding the bank size lands inside PIX_A. */
	CHECK(US_ACC_BANK_OFFSET(0u) == 0u);
	CHECK(US_ACC_BANK_OFFSET(1u) == US_POOL_ACC1_OFFSET - US_POOL_ACC_OFFSET);
	CHECK(US_ACC_BANK_OFFSET(1u) == 0x126000u);
	CHECK(US_ACC_BANK_OFFSET(1u) != US_POOL_ACC_SIZE);

	/* ACC1 must not overlap the shared telemetry block Core 1 writes: the
	 * tracker's mailbox and the accumulator are both in the carve-out and a
	 * collision would corrupt frames silently. */
	CHECK(US_POOL_ACC1_OFFSET >=
	      US_CORE1_SHARED_OFFSET + US_CORE1_SHARED_SIZE);
	CHECK(US_POOL_ACC1_OFFSET + US_POOL_ACC1_SIZE == US_POOL_USED);
	CHECK(US_POOL_ACC_OFFSET + US_POOL_ACC_SIZE <= US_POOL_PIX_A_OFFSET);

	/* Both banks, and the shared block, are inside the 8 MiB carve-out. */
	CHECK(US_POOL_USED <= US_POOL_SPAN);
	CHECK(US_POOL_ACC1_OFFSET + US_POOL_ACC1_SIZE <= US_POOL_SPAN);

	/* The bank base is 8-byte aligned: the tracker reads a whole cache line
	 * at a time and an unaligned base would split every line. */
	CHECK(((US_POOL_ACC_OFFSET + US_ACC_BANK_OFFSET(1u)) % 8u) == 0u);

	if (failures) {
		printf("FAIL: %d check(s)\n", failures);
		return 1;
	}
	printf("PASS: bank select and FRAME_SEQ wrap\n");
	return 0;
}
