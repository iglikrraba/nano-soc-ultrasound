/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * test_mmu_core1.c - host unit test for the Core 1 translation tables.
 *
 * Why this is worth testing on a PC: the interesting failures here are not
 * "does the MMU turn on" (that is one instruction) but attribute mistakes -
 * a cacheable shared buffer, an executable DDR pool, or an unmapped GIC.
 * Those are all visible in the descriptor bits, and a wrong one costs a day of
 * bring-up on the board. Byte-for-byte checks of the descriptors pin the
 * choices down.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mmu_core1.h"
#include "us_csr_map.h"

static int failures;

#define CHECK(cond)                                                          \
	do {                                                                 \
		if (!(cond)) {                                               \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++;                                          \
		}                                                            \
	} while (0)

/* ARMv7-A short-descriptor field extractors. */
static unsigned sec_type(uint32_t d) { return d & 0x3u; }
static unsigned sec_tex(uint32_t d) { return (d >> 12) & 0x7u; }
static unsigned sec_c(uint32_t d) { return (d >> 3) & 0x1u; }
static unsigned sec_b(uint32_t d) { return (d >> 2) & 0x1u; }
static unsigned sec_xn(uint32_t d) { return (d >> 4) & 0x1u; }
static unsigned sec_s(uint32_t d) { return (d >> 16) & 0x1u; }
static unsigned sec_ap(uint32_t d) { return (d >> 10) & 0x3u; }
static unsigned sec_ap2(uint32_t d) { return (d >> 15) & 0x1u; }
static unsigned sec_domain(uint32_t d) { return (d >> 5) & 0xFu; }
static uint32_t sec_base(uint32_t d) { return d & 0xFFF00000u; }

static unsigned pg_xn(uint32_t d) { return d & 0x1u; }static unsigned pg_b(uint32_t d) { return (d >> 2) & 0x1u; }
static unsigned pg_c(uint32_t d) { return (d >> 3) & 0x1u; }
static unsigned pg_tex(uint32_t d) { return (d >> 6) & 0x7u; }
static unsigned pg_ap2(uint32_t d) { return (d >> 9) & 0x1u; }
static unsigned pg_ap10(uint32_t d) { return (d >> 4) & 0x3u; }
static unsigned pg_s(uint32_t d) { return (d >> 10) & 0x1u; }
static uint32_t pg_base(uint32_t d) { return d & 0xFFFFF000u; }

/*
 * CCSIDR decoding. The bug this guards: reading CTR (opc1 = 0) instead of
 * CCSIDR (opc1 = 1) makes ways = CTR[12:3] + 1 = 1 on this core, so ways 1..3
 * were never invalidated before SCTLR.C was set. The decode is pure integer
 * math, so the host test can pin the shape and the DCISW operand down.
 */
static void test_cache_geometry(void)
{
	struct core1_cache_geom g;

	/* Cortex-A9 L1 D: 32 KiB, 4-way, 64 B lines, 128 sets. */
	CHECK(core1_l1_dcache_geometry(0x000FE01Au, &g) == 0);
	CHECK(g.ways == 4u);
	CHECK(g.sets == 128u);
	CHECK(g.line_bytes == 64u);
	CHECK(g.line_shift == 6u);
	CHECK(g.way_shift == 30u);

	/* DCISW operand: Way is the top log2(ways) bits, Set starts at
	 * line_shift. Pin one concrete (way, set). */
	CHECK(((3u << g.way_shift) | (127u << g.line_shift)) == 0xC0001FC0u);

	/* 8-way, 256 sets, 64 B: way_shift = 29. */
	CHECK(core1_l1_dcache_geometry(((255u << 13) | (7u << 3) | 2u), &g) == 0);
	CHECK(g.ways == 8u && g.sets == 256u && g.line_shift == 6u);
	CHECK(g.way_shift == 29u);

	/* 2-way, 512 sets, 32 B: way_shift = 31, line_shift = 5. */
	CHECK(core1_l1_dcache_geometry(((511u << 13) | (1u << 3) | 1u), &g) == 0);
	CHECK(g.ways == 2u && g.sets == 512u && g.line_shift == 5u);
	CHECK(g.way_shift == 31u);

	/* Single way: no Way field. */
	CHECK(core1_l1_dcache_geometry(((127u << 13) | (0u << 3) | 2u), &g) == 0);
	CHECK(g.ways == 1u && g.way_shift == 0u);

	/* The value the old code actually read: CTR = 0x83338003. Bit 31 is
	 * set (the ARMv7 CCSIDR format bit), so it must be rejected rather than
	 * decoded as ways = 1, sets = 4241. */
	CHECK(core1_l1_dcache_geometry(0x83338003u, &g) != 0);
	/* Non-power-of-two associativity is not a valid CCSIDR shape either. */
	CHECK(core1_l1_dcache_geometry(((127u << 13) | (5u << 3) | 2u), &g) != 0);
	/* Implausible line size (2^9 = 512 B). */
	CHECK(core1_l1_dcache_geometry(((127u << 13) | (3u << 3) | 5u), &g) != 0);
	/* A NULL output pointer is an error, not a crash. */
	CHECK(core1_l1_dcache_geometry(0x000FE01Au, 0) != 0);
}

static void check_normal_nc_section(const char *what, uint32_t d)
{
	int before = failures;

	CHECK(sec_type(d) == 0x2u);        /* section */
	CHECK(sec_tex(d) == 0x1u);         /* TEX=001 ... */
	CHECK(sec_c(d) == 0u);             /* ... C=0, B=0 -> Normal, non-cacheable */
	CHECK(sec_b(d) == 0u);
	CHECK(sec_s(d) == 1u);             /* shareable: two cores + fabric */
	CHECK(sec_xn(d) == 1u);            /* never execute from a fabric buffer */
	CHECK(sec_ap(d) == 0x3u);          /* AP[1:0] = 11 ... */
	CHECK(sec_ap2(d) == 0u);           /* ... AP[2] = 0 -> read/write */
	CHECK((d & 0x8C00u) == 0x0C00u);   /* literal: APX AP1 AP0 = 0 1 1 = r/w */
	CHECK(sec_domain(d) == 0u);
	if (failures != before)
		printf("  (while checking %s)\n", what);
}

static void check_device_section(const char *what, uint32_t d)
{
	int before = failures;

	CHECK(sec_type(d) == 0x2u);
	CHECK(sec_tex(d) == 0x0u);
	CHECK(sec_c(d) == 0u);
	CHECK(sec_b(d) == 0x1u);           /* B=1, TEX=0 -> shareable Device */
	CHECK(sec_s(d) == 1u);
	CHECK(sec_xn(d) == 1u);
	if (failures != before)
		printf("  (while checking %s)\n", what);
}

int main(void)
{
	uint32_t *l1, *l2;
	int i;

	test_cache_geometry();

	/* The tables must be exactly the sizes the DDR carve-out reserves, and
	 * the reservation must be big enough for both. */
	CHECK(CORE1_L1_BYTES == 16384u);
	CHECK(CORE1_L2_BYTES == 1024u);
	CHECK(US_CORE1_L1_SIZE >= CORE1_L1_BYTES);
	CHECK(US_CORE1_L2_SIZE >= CORE1_L2_BYTES);
	CHECK((US_CORE1_L1_OFFSET % 16384u) == 0u);
	CHECK((US_CORE1_L2_OFFSET % 1024u) == 0u);
	CHECK(US_CORE1_L2_OFFSET >= US_CORE1_L1_OFFSET + US_CORE1_L1_SIZE);
	CHECK(US_POOL_USED <= US_POOL_SPAN);

	l1 = aligned_alloc(16384u, CORE1_L1_BYTES);
	l2 = aligned_alloc(1024u, CORE1_L2_BYTES);
	if (!l1 || !l2) {
		printf("FAIL: out of memory\n");
		return 1;
	}
	memset(l1, 0xAA, CORE1_L1_BYTES);
	memset(l2, 0xAA, CORE1_L2_BYTES);

	core1_mmu_build_tables(l1, l2);

	/* ---- DDR3: Normal, non-cacheable, XN, identity-mapped --------------- */
	check_normal_nc_section("DDR base", l1[0]);
	CHECK(sec_base(l1[0]) == 0x00000000u);
	CHECK(sec_base(l1[1]) == 0x00100000u);
	check_normal_nc_section("DDR top", l1[1023]);
	CHECK(sec_base(l1[1023]) == 0x3FF00000u);

	/* The reserved pools must land in that region - that is the whole
	 * coherency argument for the driver's ioremap_wc() mapping. */
	CHECK((US_POOL_PHYS_BASE >> 20) < 1024u);
	check_normal_nc_section("RF pool", l1[US_POOL_PHYS_BASE >> 20]);

	/* ACC1 (0x3F586000, ADR-0003 A2) shares its 1 MiB section with the
	 * shared telemetry block and the Core 1 tables, so one section
	 * descriptor covers all three.  It must be Normal Non-Cacheable for the
	 * same reason the RF pool is: the fabric writes it, no core maintains a
	 * dirty line for it, and Core 1 reads it straight after FRAME_DONE.
	 * The two regions must not overlap either — a collision would corrupt
	 * frames silently. */
	check_normal_nc_section("ACC1",
				l1[(US_POOL_PHYS_BASE + US_POOL_ACC1_OFFSET) >> 20]);
	CHECK(((US_POOL_PHYS_BASE + US_POOL_ACC1_OFFSET) >> 20) ==
	      ((US_POOL_PHYS_BASE + US_CORE1_SHARED_OFFSET) >> 20));
	CHECK(US_POOL_ACC1_OFFSET >=
	      US_CORE1_SHARED_OFFSET + US_CORE1_SHARED_SIZE);
	CHECK(US_POOL_ACC1_OFFSET > US_POOL_ACC_OFFSET);
	CHECK(US_POOL_ACC_OFFSET + US_POOL_ACC_SIZE <= US_POOL_PIX_A_OFFSET);

	/* ---- holes ---------------------------------------------------------- */
	CHECK(l1[0x400] == 0u);            /* 0x40000000 */
	CHECK(l1[0x800] == 0u);            /* 0x80000000 */
	CHECK(l1[0xFEF] == 0u);            /* last unmapped section before 0xFF0 */

	/* ---- peripherals ---------------------------------------------------- */
	for (i = 0xFF0; i < 0xFFF; i++) {
		check_device_section("peripheral section", l1[i]);
		CHECK(sec_base(l1[i]) == ((uint32_t)i << 20));
	}

	/* ---- top 1 MiB: fine table, because OCRAM and the GIC share it ------ */
	CHECK((l1[0xFFF] & 0x3u) == 0x1u);                  /* page table */
	CHECK((l1[0xFFF] & 0xFFFFFC00u) ==
	      ((US_POOL_PHYS_BASE + US_CORE1_L2_OFFSET) & 0xFFFFFC00u));
	CHECK(sec_domain(l1[0xFFF]) == 0u);

	/* GIC distributor 0xFFFED000 -> page 237 (0xED), Device. GIC CPU
	 * interface 0xFFFEC100 -> page 236 (0xEC), Device. Device ordering is
	 * required for ICCIAR/ICCEOIR and for the private timer ISR register. */
	CHECK(pg_xn(l2[237]) == 1u);
	CHECK(pg_b(l2[237]) == 1u);
	CHECK(pg_c(l2[237]) == 0u);
	CHECK(pg_base(l2[237]) == 0xFFFED000u);
	CHECK(pg_b(l2[236]) == 1u);
	CHECK(pg_base(l2[236]) == 0xFFFEC000u);
	/* Device pages are written by Core 1 (ICCEOIR, the timer ISR/matches
	 * registers), so they must be read/write, not AP[2]=1 read-only. */
	CHECK(pg_ap2(l2[236]) == 0u);
	CHECK(pg_ap10(l2[236]) == 0x3u);
	CHECK((l2[236] & 0x230u) == 0x030u);
	/* Private timer 0xFFFEC600 is in page 236 as well. */
	CHECK(((0xFFFEC600u >> 12) & 0xFFu) == 236u);
	/* CSR block 0xFF200000 is in the section-mapped device range. */
	CHECK(US_CSR_PHYS_BASE >= 0xFF000000u && US_CSR_PHYS_BASE < 0xFFF00000u);

	/* ---- OCRAM: Outer NC, Inner WBWA, Non-Shared, EXECUTABLE ------------ */
	CHECK(pg_xn(l2[240]) == 0u);       /* 0xFFFF0000 - code lives here */
	CHECK(pg_tex(l2[240]) == 0x4u);    /* TEX=100 ...                       */
	CHECK(pg_c(l2[240]) == 0u);        /* ... C=0 ...                       */
	CHECK(pg_b(l2[240]) == 0x1u);      /* ... B=1 -> Inner WBWA, Outer NC   */
	CHECK(pg_s(l2[240]) == 0u);        /* private: ACTLR.SMP=0 keeps it in
					    * Core 1's L1 and out of the L2   */
	CHECK(l2[240] == (0xFFFF0000u | core1_mmu_page_ocram()));
	/* AP[2] (bit 9) is the read-only bit in the short-descriptor format:
	 * 1 = read-only. A read-only OCRAM makes Core 1's first stack push
	 * data-abort the moment the MMU comes on (journal 2026-11-25), and a
	 * read-only GIC page breaks ICCEOIR. Both must be AP[2]=0, AP[1:0]=11. */
	CHECK(pg_ap2(l2[240]) == 0u);
	CHECK(pg_ap10(l2[240]) == 0x3u);
	CHECK((l2[240] & 0x230u) == 0x030u);   /* literal: APX AP1 AP0 = 0 1 1 */
	CHECK(pg_base(l2[240]) == 0xFFFF0000u);
	CHECK(pg_xn(l2[255]) == 0u);
	CHECK(pg_base(l2[255]) == 0xFFFFF000u);
	CHECK(pg_tex(l2[255]) == 0x4u);
	CHECK(pg_b(l2[255]) == 0x1u);
	CHECK(pg_s(l2[255]) == 0u);

	/* Page 239 (0xFFFEF000-0xFFFEFFFF) is still device: the boundary
	 * between "device" and "OCRAM" must sit exactly at 0xFFFF0000. */
	CHECK(pg_b(l2[239]) == 1u);
	CHECK(pg_xn(l2[239]) == 1u);
	CHECK(pg_s(l2[239]) == 1u);

	/* The D-cache must not leak into anything the fabric writes: every DDR3
	 * section stays Shared + Non-Cacheable, which ACTLR.SMP = 0 keeps
	 * uncached even with SCTLR.C = 1. */
	for (i = 0; i < 1024; i++) {
		CHECK(sec_tex(l1[i]) == 0x1u);
		CHECK(sec_c(l1[i]) == 0u);
		CHECK(sec_b(l1[i]) == 0u);
		CHECK(sec_s(l1[i]) == 1u);
	}

	/* No descriptor anywhere may be read-only. Everything mapped here is
	 * written by Core 1: OCRAM (stack/.bss/.data), the device pages
	 * (ICCEOIR, timer), and the DDR sections it publishes telemetry
	 * through. This sweep is the regression guard for the AP[2] defect
	 * that cost the Milestone C bring-up (journal 2026-11-25). */
	{
		int ro = 0;

		for (i = 0; i < (int)CORE1_L2_ENTRIES; i++)
			if (pg_ap2(l2[i]) != 0u)
				ro++;
		for (i = 0; i < (int)CORE1_L1_ENTRIES; i++) {
			/* l1[0xFFF] is a page-table descriptor: bit 15 is part
			 * of the table address, not AP[2]. 0 = fault entry. */
			if (l1[i] != 0u && i != 0xFFF && sec_ap2(l1[i]) != 0u)
				ro++;
		}
		CHECK(ro == 0);
	}

	/* Every entry written: no stale 0xAA left anywhere. */
	{
		int stale = 0;

		for (i = 0; i < (int)CORE1_L1_ENTRIES; i++)
			if (l1[i] == 0xAAAAAAAAu)
				stale++;
		for (i = 0; i < (int)CORE1_L2_ENTRIES; i++)
			if (l2[i] == 0xAAAAAAAAu)
				stale++;
		CHECK(stale == 0);
	}

	/* Determinism: building twice gives identical tables. */
	{
		uint32_t *l1b = aligned_alloc(16384u, CORE1_L1_BYTES);
		uint32_t *l2b = aligned_alloc(1024u, CORE1_L2_BYTES);

		CHECK(l1b && l2b);
		if (l1b && l2b) {
			memset(l1b, 0x55, CORE1_L1_BYTES);
			memset(l2b, 0x55, CORE1_L2_BYTES);
			core1_mmu_build_tables(l1b, l2b);
			CHECK(memcmp(l1, l1b, CORE1_L1_BYTES) == 0);
			CHECK(memcmp(l2, l2b, CORE1_L2_BYTES) == 0);
		}
		free(l1b);
		free(l2b);
	}

	free(l1);
	free(l2);

	if (failures == 0) {
		printf("PASS mmu_core1: L1 16 KiB + L2 1 KiB, DDR/OCRAM NC RW, GIC device RW\n");
		return 0;
	}
	printf("FAILED mmu_core1: %d assertion(s)\n", failures);
	return 1;
}
