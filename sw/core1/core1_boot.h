/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_boot.h - Core 1 entry contract shared with Core 0 and U-Boot.
 *
 * Core 1 does not start itself. The release sequence is:
 *
 *   1. Core 0 (or U-Boot) loads the Core 1 image at 0xFFFF0000.
 *   2. Core 0 writes CORE1_GO_MAGIC to CORE1_GO_WORD_ADDR.
 *   3. Core 0 executes SEV (dsb; sev), which wakes the WFE loop in
 *      boot_trampoline.S.
 *
 * Linux must NOT write cpu1startaddr (AGENTS.md #9). U-Boot has already
 * pointed CPU1 at OCRAM base; the GO word is the only handshake this image
 * needs, and it makes the boot testable: with a zero GO word the trampoline
 * parks forever in WFE, exactly like the U-Boot loop it replaced.
 */
#ifndef CORE1_BOOT_H
#define CORE1_BOOT_H

/* The GO word lives in the last 64 B of the permitted OCRAM window, above
 * __stack_top (0xFFFFFC00), so a stack overflow cannot corrupt it. The linker
 * script fixes both addresses and asserts the image never reaches them. */
#define CORE1_GO_WORD_ADDR      0xFFFFFCC0u
#define CORE1_GO_MAGIC          0x434F5245u     /* 'CORE' */

/* Shared control block used by the Core 0 driver for telemetry. Lives in the
 * non-cacheable reserved DDR3 pool, never in OCRAM: Core 0 must be able to
 * read it while Core 1 runs. */
#define CORE1_SHARED_BLOCK_ADDR     0x3F2E0000u
#define CORE1_SHARED_BLOCK_MAGIC    0x55534246u /* 'USBF' */

#ifndef __ASSEMBLER__
#include <stdint.h>

struct core1_shared {
	uint32_t magic;         /* CORE1_SHARED_BLOCK_MAGIC once initialised   */
	uint32_t n_pw;          /* compounding depth in use                    */
	uint32_t frames_done;   /* frames observed on f2h_irq0[0]              */
	uint32_t irq_count;     /* IRQ 72 entries                             */
	uint32_t spurious_irq;  /* IRQ 72 with no enabled status bit           */
	uint32_t last_frame;    /* frame_seq of the last handled frame         */
	uint32_t last_angle;    /* angle index at the last interrupt           */
	uint32_t halt_reason;   /* non-zero = Core 1 stopped, see below        */
	uint64_t cycles_last;   /* private-timer delta for the last frame      */
};

/* halt_reason values */
#define CORE1_HALT_NONE         0u
#define CORE1_HALT_NO_POOL      1u   /* shared block not reachable / bad magic   */
#define CORE1_HALT_ASSERT       2u
#endif

#endif /* CORE1_BOOT_H */
