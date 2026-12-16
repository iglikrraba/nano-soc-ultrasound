/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_boot.h - Core 1 entry contract shared with Core 0 and U-Boot.
 *
 * Core 1 does not start itself. U-Boot places the immutable release stub at
 * 0xFFFFFE00 (boot_stub.S) once, and points CPU1's reset vector there. The
 * release sequence is then:
 *
 *   1. Core 0 maps OCRAM and copies the image to 0xFFFF0000-0xFFFFFBFF.
 *   2. Core 0 executes DSB.
 *   3. Core 0 writes CORE1_GO_MAGIC to CORE1_GO_WORD_ADDR, DSB, then SEV.
 *   4. The stub wakes from WFE, executes ICIALLU; BPIALL; DSB; ISB and
 *      branches to 0xFFFF0000.
 *   5. _start consumes the GO token and boots FreeRTOS.
 *
 * Linux must NOT write cpu1startaddr (CONTRIBUTING.md #9). The stub is entered only
 * out of reset; the GO word is the handshake for every subsequent release and
 * makes the boot testable: with a zero GO word CPU1 parks in WFE exactly like
 * the U-Boot loop it replaced. The image itself keeps the same WFE/GO loop at
 * _start, so a U-Boot that releases CPU1 directly at 0xFFFF0000 still works.
 */
#ifndef CORE1_BOOT_H
#define CORE1_BOOT_H

/* OCRAM layout. The image window is what the Linux loader owns; the stub is
 * placed by U-Boot and never rewritten. */
#define CORE1_IMAGE_ADDR        0xFFFF0000u
#define CORE1_IMAGE_MAX         0x0000FC00u     /* ends at 0xFFFFFBFF */
#define CORE1_STUB_ADDR         0xFFFFFE00u
#define CORE1_STUB_SIZE         0x00000200u

/* The GO word lives in the last 64 B of the permitted OCRAM window, above
 * __stack_top (0xFFFFFC00), so a stack overflow cannot corrupt it. The linker
 * script fixes both addresses and asserts the image never reaches them. */
#define CORE1_GO_WORD_ADDR      0xFFFFFCC0u
#define CORE1_GO_MAGIC          0x434F5245u     /* 'CORE' */

/* Shared control block used by the Core 0 driver for telemetry. Lives in the
 * non-cacheable reserved DDR3 pool, never in OCRAM: Core 0 must be able to
 * read it while Core 1 runs. The offset is part of the pool ABI, so it comes
 * from us_csr_map.h rather than being repeated here. */
#include "us_csr_map.h"

#define CORE1_SHARED_BLOCK_ADDR \
	(US_POOL_PHYS_BASE + US_CORE1_SHARED_OFFSET)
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
