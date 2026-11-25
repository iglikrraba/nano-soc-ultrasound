/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * mmu_core1.h - Core 1 L1/L2 translation tables.
 *
 * The A9 MMU is enabled with short-descriptor section mapping for the whole
 * 4 GiB, except the top 1 MiB. That megabyte holds both the GIC (0xFFFEC100 /
 * 0xFFFED000) and OCRAM (0xFFFF0000), which are 1 MB-section neighbours, so a
 * section map cannot give the GIC Device attributes and OCRAM Normal memory at
 * the same time. It therefore gets a 1 KiB L2 fine table with 4 KiB pages.
 *
 * Attribute choices, and why they matter for an AMP system:
 *
 *   DDR3 0x00000000-0x3FFFFFFF   Normal, Non-Cacheable, XN, shared
 *       The reserved pools are written by the fabric (F2S masters) and read by
 *       both cores. There is no coherency between the fabric and the A9s
 *       (ADR-0002 #2), so the only sound mapping is non-cacheable on every
 *       master. Core 0 reaches the same pages through ioremap_wc(), so neither
 *       side ever has a dirty line and no cache maintenance is needed. XN keeps
 *       Core 1 from executing out of a buffer the fabric can write.
 *
 *   OCRAM 0xFFFF0000-0xFFFFFFFF   Normal, Non-Cacheable, executable
 *       Code, vectors, ISRs and the FreeRTOS heap. Non-cacheable because
 *       Core 0 may load or patch this image over /dev/mem while Core 1 is
 *       parked; once the GO word is written the image is immutable and
 *       enabling the I-cache is safe (see core1_mmu_init()).
 *
 *   0xFF000000-0xFFEFFFFF         Device (strongly ordered), XN, shareable
 *       GIC, timers, every HPS peripheral. Device ordering is required for
 *       ICCIAR/ICCEOIR and for the private timer ISR register.
 *
 *   0x40000000-0xFEFFFFFF         unmapped - translation fault
 *
 * The tables live in Non-Cacheable reserved DDR3, not in .bss: they must be
 * exactly 16 KiB + 1 KiB and 16 KiB / 1 KiB aligned, at a fixed physical
 * address Core 0 can verify. Nothing writes them after boot, so being outside
 * the cache needs no maintenance.
 */
#ifndef MMU_CORE1_H
#define MMU_CORE1_H

#include <stdint.h>

#define CORE1_L1_ENTRIES        4096u
#define CORE1_L1_BYTES          16384u      /* 4096 x 4 B, 16 KiB            */
#define CORE1_L1_ALIGN          16384u
#define CORE1_L2_ENTRIES        256u
#define CORE1_L2_BYTES          1024u       /* 256 x 4 B, 1 KiB              */
#define CORE1_L2_ALIGN          1024u

/* Section descriptor helpers, ARMv7-A short-descriptor format.
 *
 * AP[2:0] for the short-descriptor format (ARM ARM B3-27, restated in
 * arch/arm/mm/proc-macros.S as "APX AP1 AP0 -> SVC/User"):
 *
 *   000 -> r/w, no access      001 -> r/w, r/w      010 -> r/o, no access
 *   011 -> r/o, r/o            1x1 -> r/o           111 -> r/o, r/o
 *
 * AP[2] is the read-only bit: **1 means read-only**, at every level. The
 * writable encoding is AP[2]=0 with AP[1:0]=11. Get this wrong and the first
 * store through the mapping data-aborts, which is what happened on silicon
 * (Core 1 took a data abort on its first stack push, journal 2026-11-25).
 */
#define CORE1_SEC_TYPE          0x2u
#define CORE1_SEC_AP_FULL       0xC00u      /* AP[2]=bit15=0, AP[1:0]=11 -> RW */
#define CORE1_SEC_S             (1u << 16)
#define CORE1_SEC_XN            (1u << 4)
#define CORE1_SEC_TEX(val)      ((uint32_t)(val) << 12)
#define CORE1_SEC_B             (1u << 2)

/* Small-page (L2) descriptor helpers. */
#define CORE1_PG_TYPE           0x2u
#define CORE1_PG_AP_FULL        0x030u      /* AP[2]=bit9=0, AP[1:0]=11 -> RW.
					     * 0x230 sets AP[2]=1 = read-only
					     * and faults every store. */
#define CORE1_PG_S              (1u << 10)
#define CORE1_PG_XN             (1u << 0)
#define CORE1_PG_TEX(val)       ((uint32_t)(val) << 6)
#define CORE1_PG_B              (1u << 2)
#define CORE1_L2_TYPE_TABLE     0x1u

/*
 * Build both tables into caller-supplied memory. Pure C, no barriers, no
 * system registers: this is the part the host unit test drives.
 *
 * Every entry is written, so a table in NORAM/NOLOAD DDR needs no zeroing.
 */
void core1_mmu_build_tables(uint32_t *l1, uint32_t *l2);

/* Descriptors, exposed so the test can assert the exact attribute bits. */
uint32_t core1_mmu_section_normal_nc(void);
uint32_t core1_mmu_section_device(void);
uint32_t core1_mmu_page_normal_nc(void);
uint32_t core1_mmu_page_device(void);

/* ARM only: build the tables at their fixed physical address, program TTBR0 /
 * DACR / TTBCR and switch the MMU on. Never returns a value; a failure here is
 * a hard fault by design. */
void core1_mmu_init(void);

#endif /* MMU_CORE1_H */
