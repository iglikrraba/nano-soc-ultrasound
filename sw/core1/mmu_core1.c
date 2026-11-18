/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * mmu_core1.c - Core 1 translation tables and MMU enable.
 *
 * See mmu_core1.h for the attribute decisions. The tables are at fixed
 * physical addresses inside the reserved DDR3 carve-out rather than in .bss,
 * because .bss is in OCRAM and we do not want the page table competing with
 * the 64 KiB the kernel and stack already have to share.
 */
#include "mmu_core1.h"

#include "us_csr_map.h"

/* Fixed table addresses, Non-Cacheable reserved DDR3. */
#define CORE1_L1_TABLE_ADDR     (US_POOL_PHYS_BASE + US_CORE1_L1_OFFSET)
#define CORE1_L2_TABLE_ADDR     (US_POOL_PHYS_BASE + US_CORE1_L2_OFFSET)

/* Compile-time alignment guarantee; the host test re-checks it at run time. */
_Static_assert((CORE1_L1_TABLE_ADDR % CORE1_L1_ALIGN) == 0,
	       "L1 table must be 16 KiB aligned");
_Static_assert((CORE1_L2_TABLE_ADDR % CORE1_L2_ALIGN) == 0,
	       "L2 table must be 1 KiB aligned");
_Static_assert(US_CORE1_L1_SIZE >= CORE1_L1_BYTES, "L1 reservation too small");
_Static_assert(US_CORE1_L2_SIZE >= CORE1_L2_BYTES, "L2 reservation too small");

/* Section index boundaries. */
#define DDR_END_SECTION         0x400u      /* 1 GiB / 1 MiB                */
#define DEV_FIRST_SECTION       0xFF0u      /* 0xFF000000                   */
#define FINE_SECTION            0xFFFu      /* 0xFFF00000 -> L2 table       */
#define FINE_OCRAM_FIRST_PAGE   240u        /* (0xFFFF0000 - 0xFFF00000)/4K */
#define FINE_PAGES              256u

uint32_t core1_mmu_section_normal_nc(void)
{
	return CORE1_SEC_TYPE | CORE1_SEC_AP_FULL | CORE1_SEC_S |
	       CORE1_SEC_TEX(1u) | CORE1_SEC_XN;   /* TEX=001,C=0,B=0 -> NC     */
}

uint32_t core1_mmu_section_device(void)
{
	return CORE1_SEC_TYPE | CORE1_SEC_AP_FULL | CORE1_SEC_S |
	       CORE1_SEC_B | CORE1_SEC_XN;         /* TEX=000,C=0,B=1 -> SO     */
}

uint32_t core1_mmu_page_normal_nc(void)
{
	return CORE1_PG_TYPE | CORE1_PG_AP_FULL | CORE1_PG_S |
	       CORE1_PG_TEX(1u);                   /* XN clear: OCRAM executes  */
}

uint32_t core1_mmu_page_device(void)
{
	return CORE1_PG_TYPE | CORE1_PG_AP_FULL | CORE1_PG_S |
	       CORE1_PG_B | CORE1_PG_XN;
}

void core1_mmu_build_tables(uint32_t *l1, uint32_t *l2)
{
	uint32_t i;
	uint32_t sec_nc = core1_mmu_section_normal_nc();
	uint32_t sec_dev = core1_mmu_section_device();

	for (i = 0; i < CORE1_L1_ENTRIES; i++) {
		uint32_t desc;

		if (i < DDR_END_SECTION) {
			/* DDR3: Normal NC, XN (fabric may write it). */
			desc = (i << 20) | sec_nc;
		} else if (i == FINE_SECTION) {
			/* Top 1 MiB: 4 KiB pages, so OCRAM and the GIC get
			 * different attributes. Domain 0, type 0b01. */
			desc = (CORE1_L2_TABLE_ADDR & 0xFFFFFC00u) |
			       (0u << 5) | CORE1_L2_TYPE_TABLE;
		} else if (i >= DEV_FIRST_SECTION && i < FINE_SECTION) {
			/* Peripherals: Device, XN, shareable. */
			desc = (i << 20) | sec_dev;
		} else {
			/* Not mapped: translation fault, which is what we
			 * want for the holes in the HPS map. */
			desc = 0u;
		}
		l1[i] = desc;
	}

	/* L2 page table for 0xFFF00000-0xFFFFFFFF. */
	for (i = 0; i < CORE1_L2_ENTRIES; i++) {
		uintptr_t page = 0xFFF00000u + (i * 0x1000u);

		if (i >= FINE_OCRAM_FIRST_PAGE) {
			/* 0xFFFF0000-0xFFFFFFFF: OCRAM, Normal NC, executable. */
			l2[i] = (uint32_t)(page & 0xFFFFF000u) |
				core1_mmu_page_normal_nc();
		} else {
			/* GIC, timers, everything else: Device. */
			l2[i] = (uint32_t)(page & 0xFFFFF000u) |
				core1_mmu_page_device();
		}
	}
}

#ifdef __arm__
void core1_mmu_init(void)
{
	uint32_t *l1 = (uint32_t *)CORE1_L1_TABLE_ADDR;
	uint32_t *l2 = (uint32_t *)CORE1_L2_TABLE_ADDR;
	uint32_t sctlr;

	core1_mmu_build_tables(l1, l2);
	__asm volatile("dsb" ::: "memory");

	/* TTBCR = 0: all addresses use TTBR0. */
	__asm volatile("mcr p15, 0, %0, c2, c0, 2" ::"r"(0u) : "memory");
	/* DACR = 0x1: domain 0 is a client (every descriptor below uses it). */
	__asm volatile("mcr p15, 0, %0, c3, c0, 0" ::"r"(1u) : "memory");
	/* TTBR0 = L1 table, inner/outer Non-Cacheable (RGN bits 0). */
	__asm volatile("mcr p15, 0, %0, c2, c0, 0" ::"r"((uint32_t)CORE1_L1_TABLE_ADDR)
		       : "memory");
	__asm volatile("dsb" ::: "memory");
	__asm volatile("isb" ::: "memory");

	/* TLBIALL: drop any stale TLB entry from the pre-MMU identity world. */
	__asm volatile("mcr p15, 0, %0, c8, c7, 0" ::"r"(0u) : "memory");
	__asm volatile("dsb" ::: "memory");
	__asm volatile("isb" ::: "memory");

	__asm volatile("mrc p15, 0, %0, c1, c0, 0" : "=r"(sctlr));
	sctlr |= (1u << 0);     /* M: MMU enable                                */
	sctlr |= (1u << 12);    /* I: I-cache. The image is immutable once the
				 *    GO word is written and we invalidated
				 *    I-cache before enabling, so this is safe
				 *    and saves most of the OCRAM fetch cost. */
	sctlr &= ~(1u << 2);    /* C: D-cache stays off. No shared page is
				 *    cacheable, and Core 1's own write traffic is
				 *    small; enabling D-cache needs the pool layout
				 *    re-argued, so it is deliberately not done
				 *    here. */
	sctlr &= ~(1u << 1);    /* A: no strict alignment faults (FreeRTOS
				 *    and memcpy are 32-bit clean, but the switch
				 *    is left off until Core 1 code is audited) */
	__asm volatile("mcr p15, 0, %0, c1, c0, 0" ::"r"(sctlr) : "memory");
	__asm volatile("isb" ::: "memory");
}
#endif /* __arm__ */
