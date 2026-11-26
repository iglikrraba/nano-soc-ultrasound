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
	       CORE1_PG_TEX(1u);                   /* TEX=001,C=0,B=0 -> NC     */
}

/*
 * OCRAM: Outer Non-Cacheable, Inner Write-Back Write-Allocate, Non-Shared.
 * TEX=100, C=0, B=1 is the short-descriptor encoding for "Outer NC, Inner
 * WBWA" (the A9 MPCore TRM's memory-attribute table; the Cyclone V TRM only
 * places the registers). S=0 plus ACTLR.SMP=0 is what makes the A9 use its
 * private L1 and not treat the page as shared/uncached, and Outer NC means the
 * shared PL310 L2 never allocates a line, so Core 0 has nothing to maintain.
 * AP[2]=0, AP[1:0]=11 keeps it read/write; XN is clear because code runs here.
 */
uint32_t core1_mmu_page_ocram(void)
{
	return CORE1_PG_TYPE | CORE1_PG_AP_FULL | CORE1_PG_B |
	       CORE1_PG_TEX(4u);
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
			/* 0xFFFF0000-0xFFFFFFFF: OCRAM, Outer NC / Inner WBWA,
			 * non-shared, executable: Core 1's private L1. */
			l2[i] = (uint32_t)(page & 0xFFFFF000u) |
				core1_mmu_page_ocram();
		} else {
			/* GIC, timers, everything else: Device. */
			l2[i] = (uint32_t)(page & 0xFFFFF000u) |
				core1_mmu_page_device();
		}
	}
}

/*
 * Decode CCSIDR. Kept outside the __arm__ block: the failure mode this guards
 * against (a wrong associativity leaves dirty write-back lines behind) is a
 * pure integer mistake, and a host test can pin it down without a board.
 */
int core1_l1_dcache_geometry(uint32_t ccsidr, struct core1_cache_geom *g)
{
	uint32_t line_shift = (ccsidr & 0x7u) + 4u;
	uint32_t ways = ((ccsidr >> 3) & 0x3FFu) + 1u;
	uint32_t sets = ((ccsidr >> 13) & 0x7FFFu) + 1u;
	uint32_t way_shift = (ways > 1u) ?
			     (uint32_t)__builtin_clz(ways - 1u) : 0u;

	if (g == 0)
		return -1;
	/* Bit 31 is the ARMv7 CCSIDR format/WT bit and must be 0 for the layout
	 * decoded above. A value with it set is not a CCSIDR at all - CTR, for
	 * one, is 0x83338003 on this core - so refuse it instead of sweeping a
	 * nonsense range. */
	if ((ccsidr & 0x80000000u) != 0u)
		return -1;
	if ((ways & (ways - 1u)) != 0u || (sets & (sets - 1u)) != 0u)
		return -1;
	if (line_shift < 4u || line_shift > 8u)
		return -1;
	/* The Set field (log2(sets) bits starting at line_shift) must not run
	 * into the Way field at the top of the operand. */
	{
		uint32_t set_bits = (uint32_t)__builtin_ctz(sets);

		if (line_shift + set_bits > (ways > 1u ? way_shift : 32u))
			return -1;
	}

	g->line_bytes = 1u << line_shift;
	g->line_shift = line_shift;
	g->ways = ways;
	g->way_shift = way_shift;
	g->sets = sets;
	return 0;
}

#ifdef __arm__
/*
 * Invalidate every set and way of this core's L1 D-cache (DCISW, c7/c6/2).
 * Geometry comes from CCSIDR, not from CTR and not from a hard-coded shape:
 * CTR[12:3] is the (zero) ERG field, so decoding it as associativity gives
 * ways = 1 and leaves ways 1..3 dirty - with a write-back OCRAM mapping those
 * lines later evict into shared memory and kill the other core (journal
 * 2026-11-25/26).
 */
static void core1_l1_dcache_invalidate_all(void)
{
	struct core1_cache_geom g;
	uint32_t ccsidr;
	uint32_t set;
	uint32_t way;

	/* CCSELR = 0 selects level 1, data. The ISB is what makes the
	 * selection architecturally visible to the CCSIDR read. */
	__asm volatile("mcr p15, 2, %0, c0, c0, 0" ::"r"(0u) : "memory");
	__asm volatile("isb" ::: "memory");
	/* CCSIDR: opc1 = 1 (not 0 - opc1=0 reads CTR, c0/c0/1). */
	__asm volatile("mrc p15, 1, %0, c0, c0, 0" : "=r"(ccsidr));

	if (core1_l1_dcache_geometry(ccsidr, &g) != 0) {
		/* A Cortex-A9 L1 D-cache is always 32 KiB, 4-way, 64 B lines.
		 * If the read cannot be decoded, sweep that known shape: doing
		 * nothing leaves power-on dirty lines that will evict into
		 * shared DDR3 the moment SCTLR.C is set. */
		g.line_bytes = 64u;
		g.line_shift = 6u;
		g.ways = 4u;
		g.way_shift = 30u;
		g.sets = 128u;
	}

	for (way = 0u; way < g.ways; way++) {
		for (set = 0u; set < g.sets; set++) {
			uint32_t sw = (way << g.way_shift) |
				      (set << g.line_shift);

			__asm volatile("mcr p15, 0, %0, c7, c6, 2" ::"r"(sw)
				       : "memory");
		}
	}
}

void core1_mmu_init(void)
{
	uint32_t *l1 = (uint32_t *)CORE1_L1_TABLE_ADDR;
	uint32_t *l2 = (uint32_t *)CORE1_L2_TABLE_ADDR;
	uint32_t sctlr;

	core1_mmu_build_tables(l1, l2);
	__asm volatile("dsb" ::: "memory");

	/* Drop anything the boot path may have cached (the boot stub already
	 * does ICIALLU/BPIALL, but Core 1 owns its own caches and nothing here
	 * may rely on what ran before). D-cache is off at this point, so this
	 * is belt and braces; it is required before C is set. */
	__asm volatile("mcr p15, 0, %0, c7, c5, 0" ::"r"(0u) : "memory");
	__asm volatile("mcr p15, 0, %0, c7, c5, 6" ::"r"(0u) : "memory");
	core1_l1_dcache_invalidate_all();
	__asm volatile("dsb" ::: "memory");
	__asm volatile("isb" ::: "memory");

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

	/* ACTLR.SMP (bit 6) = 0, before any cache is enabled. Core 1 is not part
	 * of a coherency domain: Linux never knows it exists, so it must not
	 * take part in SMP maintenance broadcasts, and with SMP=0 the A9 treats
	 * every shareable Normal page as Non-Cacheable - which is the whole
	 * reason the DDR3 pools can be mapped S=1 without cache maintenance.
	 * Read-modify-write: the other ACTLR controls keep their reset values. */
	{
		uint32_t actlr;

		__asm volatile("mrc p15, 0, %0, c1, c0, 1" : "=r"(actlr));
		actlr &= ~(1u << 6);
		__asm volatile("mcr p15, 0, %0, c1, c0, 1" ::"r"(actlr)
			       : "memory");
	}
	__asm volatile("isb" ::: "memory");

	__asm volatile("mrc p15, 0, %0, c1, c0, 0" : "=r"(sctlr));
	/* TRE (bit 28) selects the ARMv7 TEX remap scheme. The descriptors here
	 * are written in the unremapped encoding (TEX=100 / C=0 / B=1 means
	 * Outer NC, Inner WBWA), so TRE must be 0 or every attribute above
	 * silently changes meaning. U-Boot leaves it 0; clear it explicitly so
	 * the image never depends on that. */
	sctlr &= ~(1u << 28);   /* TRE: unremapped TEX encoding                */
	/* V (bit 13): 1 would take exceptions at 0xFFFF0000 instead of the
	 * VBAR the trampoline programmed (0xFFFF0400). VBAR is the contract. */
	sctlr &= ~(1u << 13);   /* V: low vectors / use VBAR                   */
	sctlr |= (1u << 0);     /* M: MMU enable                                */
	sctlr |= (1u << 12);    /* I: I-cache. The image is immutable once the
				 *    GO word is written and we invalidated
				 *    I-cache before enabling.                     */
	sctlr |= (1u << 2);     /* C: D-cache. Only the OCRAM pages are
				 *    Inner-WBWA Non-Shared; every DDR3 page is
				 *    S=1, which ACTLR.SMP=0 keeps Non-Cacheable,
				 *    so the fabric-written pools never enter a
				 *    cache. Every set/way was invalidated
				 *    above.                                      */
	sctlr |= (1u << 11);    /* Z: branch prediction. The image is immutable
				 *    and I-cache invalidation happened first.     */
	sctlr &= ~(1u << 1);    /* A: no strict alignment faults (FreeRTOS
				 *    and memcpy are 32-bit clean, but the switch
				 *    is left off until Core 1 code is audited) */
	__asm volatile("mcr p15, 0, %0, c1, c0, 0" ::"r"(sctlr) : "memory");
	__asm volatile("isb" ::: "memory");
}
#endif /* __arm__ */
