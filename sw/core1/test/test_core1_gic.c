/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * test_core1_gic.c - host unit test for core1_gic.c.
 *
 * The point of this test is not the register values (those are documented in
 * the header) but the AMP invariant: Core 1's GIC bring-up must be provably
 * unable to disable or re-route an interrupt that Core 0 owns. The fake
 * register file makes every write visible, so "never writes ICDDCR" is a
 * measured property, not a comment.
 *
 * Build and run with `make -C sw/core1/test`; no cross toolchain needed.
 */
#include <stdio.h>
#include <string.h>

#include "core1_gic.h"

#define GICD_BYTES 0x1000u
#define GICC_BYTES 0x100u

static unsigned char gicd_mem[GICD_BYTES] __attribute__((aligned(8)));
static unsigned char gicc_mem[GICC_BYTES] __attribute__((aligned(8)));

static int failures;

#define CHECK(cond)                                                          \
	do {                                                                 \
		if (!(cond)) {                                               \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++;                                          \
		}                                                            \
	} while (0)

static uint32_t *gicd32(void) { return (uint32_t *)gicd_mem; }
static uint32_t *gicc32(void) { return (uint32_t *)gicc_mem; }

#define GICD_SENTINEL 0xC0DE0000u
#define ISEN_SENTINEL 0xDEADBEE0u

/*
 * Cortex-A9 (PL390) implements the 1-N model for SPIs: the LSB of every SPI
 * bit-pair in ICDICFR is read-only 1. A level-sensitive SPI therefore reads
 * back 0b01 and an edge-triggered one 0b11 - never 0b00/0b10. Modelled here
 * because a fake register file that returns 0b00 for "level" hides the exact
 * defect that deadlocked Core 1 on silicon (journal 2026-11-25).
 *
 * Words 0 and 1 (SGIs and PPIs) keep 0xFFFFFFFF: the PPI pair is not what the
 * boot path's readback check inspects, and a stray write there stays visible.
 */
#define ICFGR_SPI_LEVEL 0x55555555u   /* every SPI pair = 0b01, level       */

static uint32_t icfgr_pair(uint32_t id)
{
	return (gicd32()[(GICD_ICFGR / 4u) + (id / 16u)] >>
		(2u * (id % 16u))) & 0x3u;
}

static void set_icfgr_pair(uint32_t id, uint32_t val)
{
	uint32_t *w = &gicd32()[(GICD_ICFGR / 4u) + (id / 16u)];
	uint32_t shift = 2u * (id % 16u);

	*w = (*w & ~(0x3u << shift)) | ((val & 0x3u) << shift);
}

static void fake_gic_reset(void)
{
	unsigned i;

	memset(gicd_mem, 0, sizeof(gicd_mem));
	memset(gicc_mem, 0, sizeof(gicc_mem));

	/* ICDDCR: a sentinel that a write of EnableGrp0 would destroy. */
	gicd32()[GICD_CTLR / 4] = GICD_SENTINEL;

	/* Every ISENABLER word carries a distinctive value, so we can tell a
	 * write-1-to-set on one word from a read-modify-write of the block. */
	for (i = 0; i < 8; i++)
		gicd32()[(GICD_ISENABLER / 4) + i] = ISEN_SENTINEL | i;

	/* Neighbouring priorities/targets: Core 0's SPIs. */
	for (i = 0; i < 256; i++) {
		gicd_mem[0x400 + i] = 0x11;      /* IPRIORITYR */
		gicd_mem[0x800 + i] = 0x01;      /* ITARGETSR -> CPU0 */
	}

	/* ICFGR: the A9 reports a level-sensitive SPI as 0b01 (1-N model, RO
	 * LSB), which is the state f2h_irq0 needs and what Core 1 must accept.
	 * The SPI words start at index 2; words 0/1 are SGIs/PPIs. */
	for (i = 0; i < 64; i++)
		gicd32()[(GICD_ICFGR / 4) + i] =
			(i < 2) ? 0xFFFFFFFFu : ICFGR_SPI_LEVEL;
}

static void test_cpu_init(void)
{
	struct core1_gic gic;

	fake_gic_reset();
	core1_gic_init_bases(&gic, (uintptr_t)gicd_mem, (uintptr_t)gicc_mem);
	core1_gic_cpu_init(&gic);

	CHECK(gicc32()[GICC_CTLR / 4] == 0x1u);
	CHECK(gicc32()[GICC_PMR / 4] == 0xFFu);
	CHECK(gicc32()[GICC_BPR / 4] == 0x0u);

	/* The invariant. */
	CHECK(gicd32()[GICD_CTLR / 4] == GICD_SENTINEL);

	/* Nothing in the distributor moved either. */
	{
		unsigned i;

		for (i = 0; i < 8; i++)
			CHECK(gicd32()[(GICD_ISENABLER / 4) + i] ==
			      (ISEN_SENTINEL | i));
	}
}

static void test_enable_spi(void)
{
	struct core1_gic gic;
	int rc;

	fake_gic_reset();
	core1_gic_init_bases(&gic, (uintptr_t)gicd_mem, (uintptr_t)gicc_mem);

	/* State the hardware would report before Core 1 touches anything: a
	 * level-sensitive SPI reads back 0b01, not 0b00. */
	CHECK(icfgr_pair(US_GIC_ID_CORE1) == 0x1u);

	rc = core1_gic_enable_spi(&gic, US_GIC_ID_CORE1, US_GIC_PRIO_CORE1_IRQ,
				  US_GIC_TARGET_CPU1);
	CHECK(rc == 0);

	/* GIC 72 = SPI 40 -> ISENABLER word 2, bit 8.
	 *
	 * The fake register file has no write-1-to-set semantics: it stores what
	 * it is given. So the expected value is exactly 1 << 8 - a
	 * read-modify-write would have left the sentinel visible, and a write of
	 * GICD_CTLR's enable bit would show up in the check below. */
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 2] == (1u << 8));

	/* Every other word is byte-identical. */
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 0] == (ISEN_SENTINEL | 0));
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 1] == (ISEN_SENTINEL | 1));
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 3] == (ISEN_SENTINEL | 3));
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 7] == (ISEN_SENTINEL | 7));

	/* One byte of priority and one byte of target, nobody else's. */
	CHECK(gicd_mem[0x400 + US_GIC_ID_CORE1] == US_GIC_PRIO_CORE1_IRQ);
	CHECK(gicd_mem[0x400 + US_GIC_ID_CORE1 - 1] == 0x11);
	CHECK(gicd_mem[0x400 + US_GIC_ID_CORE1 + 1] == 0x11);
	CHECK(gicd_mem[0x800 + US_GIC_ID_CORE1] == US_GIC_TARGET_CPU1);
	CHECK(gicd_mem[0x800 + US_GIC_ID_CORE1 - 1] == 0x01);

	/* Level-sensitive trigger is left alone: still 0b01 everywhere. */
	CHECK(icfgr_pair(US_GIC_ID_CORE1) == 0x1u);
	CHECK(gicd32()[(GICD_ICFGR / 4) + 4] == ICFGR_SPI_LEVEL);
	CHECK(gicd32()[(GICD_ICFGR / 4) + 5] == ICFGR_SPI_LEVEL);

	/* And still no distributor enable. */
	CHECK(gicd32()[GICD_CTLR / 4] == GICD_SENTINEL);
}

static void test_reject_edge_triggered_spi(void)
{
	struct core1_gic gic;
	uint32_t *icfgr;
	int rc;

	fake_gic_reset();
	core1_gic_init_bases(&gic, (uintptr_t)gicd_mem, (uintptr_t)gicc_mem);

	/* Pretend someone configured SPI 40 as edge-sensitive. On the A9 the
	 * 1-N model makes that read back 0b11, not 0b10. */
	icfgr = &gicd32()[(GICD_ICFGR / 4) + 4];
	*icfgr |= (0x2u << (2u * (US_GIC_ID_CORE1 % 16u)));
	CHECK(icfgr_pair(US_GIC_ID_CORE1) == 0x3u);

	rc = core1_gic_enable_spi(&gic, US_GIC_ID_CORE1, US_GIC_PRIO_CORE1_IRQ,
				  US_GIC_TARGET_CPU1);

	CHECK(rc == -1);
	/* Refused *before* enabling, and without "fixing" the trigger type
	 * behind Core 0's back. */
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 2] == (ISEN_SENTINEL | 2));
	CHECK(gicd_mem[0x400 + US_GIC_ID_CORE1] == 0x11);
	CHECK(gicd_mem[0x800 + US_GIC_ID_CORE1] == 0x01);

	/* Out-of-range IDs are refused too. */
	CHECK(core1_gic_enable_spi(&gic, 31, 0xC0, 0x02) == -2);
	CHECK(core1_gic_enable_spi(&gic, 1020, 0xC0, 0x02) == -2);
}

static void test_icfgr_one_n_model(void)
{
	struct core1_gic gic;
	int rc;

	/* The encoding matrix the check must implement: bit 1 selects edge, bit
	 * 0 is read-only 1 on an SPI, so level = 0b01 and edge = 0b11. A part
	 * that implements both bits reports edge as 0b10, which must be refused
	 * as well - the test keys on bit 1, not on one magic value. */

	/* 0b01 (level, A9): accepted and enabled. */
	fake_gic_reset();
	core1_gic_init_bases(&gic, (uintptr_t)gicd_mem, (uintptr_t)gicc_mem);
	CHECK(icfgr_pair(US_GIC_ID_CORE1) == 0x1u);
	rc = core1_gic_enable_spi(&gic, US_GIC_ID_CORE1, US_GIC_PRIO_CORE1_IRQ,
				  US_GIC_TARGET_CPU1);
	CHECK(rc == 0);
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 2] == (1u << 8));

	/* 0b11 (edge, A9): refused before anything is written. */
	fake_gic_reset();
	core1_gic_init_bases(&gic, (uintptr_t)gicd_mem, (uintptr_t)gicc_mem);
	set_icfgr_pair(US_GIC_ID_CORE1, 0x3u);
	rc = core1_gic_enable_spi(&gic, US_GIC_ID_CORE1, US_GIC_PRIO_CORE1_IRQ,
				  US_GIC_TARGET_CPU1);
	CHECK(rc == -1);
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 2] == (ISEN_SENTINEL | 2));
	CHECK(gicd_mem[0x400 + US_GIC_ID_CORE1] == 0x11);

	/* 0b10 (edge on a both-bits-implemented part): refused too. */
	fake_gic_reset();
	core1_gic_init_bases(&gic, (uintptr_t)gicd_mem, (uintptr_t)gicc_mem);
	set_icfgr_pair(US_GIC_ID_CORE1, 0x2u);
	CHECK(core1_gic_enable_spi(&gic, US_GIC_ID_CORE1, US_GIC_PRIO_CORE1_IRQ,
				   US_GIC_TARGET_CPU1) == -1);
}

static void test_enable_ppi(void)
{
	struct core1_gic gic;

	fake_gic_reset();
	core1_gic_init_bases(&gic, (uintptr_t)gicd_mem, (uintptr_t)gicc_mem);

	core1_gic_enable_ppi(&gic, US_GIC_ID_PPI_TIMER, US_GIC_PRIO_TICK);

	/* PPI 29 -> ISENABLER word 0, bit 29. Exactly one bit, no RMW. */
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 0] == (1u << 29));
	CHECK(gicd_mem[0x400 + US_GIC_ID_PPI_TIMER] == US_GIC_PRIO_TICK);

	/* PPI trigger config is banked per CPU, so an RMW here is safe; the
	 * two bits for ID 29 must end up level-sensitive (0b00). */
	CHECK((gicd32()[(GICD_ICFGR / 4) + 1] & (0x3u << (2u * 13u))) == 0u);
	/* The neighbouring PPI 28 keeps its configuration. */
	CHECK((gicd32()[(GICD_ICFGR / 4) + 1] & (0x3u << (2u * 12u))) ==
	      (0x3u << (2u * 12u)));

	/* No SPI word touched, no ICDDCR write. */
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 2] == (ISEN_SENTINEL | 2));
	CHECK(gicd32()[GICD_CTLR / 4] == GICD_SENTINEL);

	/* Non-PPI IDs are ignored, not mis-programmed. */
	core1_gic_enable_ppi(&gic, 40, 0xC0);
	CHECK(gicd32()[(GICD_ISENABLER / 4) + 1] == (ISEN_SENTINEL | 1));
}

static void test_ack_eoi(void)
{
	struct core1_gic gic;
	uint32_t iar = (0x2u << 10) | US_GIC_ID_CORE1;   /* CPU-ID field set */

	fake_gic_reset();
	core1_gic_init_bases(&gic, (uintptr_t)gicd_mem, (uintptr_t)gicc_mem);

	gicc32()[GICC_IAR / 4] = iar;
	CHECK(core1_gic_ack(&gic) == iar);

	core1_gic_eoi(&gic, iar);
	/* The whole value goes back, CPU-ID included: writing only the ID is a
	 * common GICv2 bug that can end the wrong interrupt. */
	CHECK(gicc32()[GICC_EOIR / 4] == iar);

	/* The return is the raw IAR, not a pre-masked ID. The caller masks, and
	 * 1023 is the spurious value it must ignore. */
	gicc32()[GICC_IAR / 4] = US_GIC_ID_SPURIOUS;
	CHECK(core1_gic_ack(&gic) == US_GIC_ID_SPURIOUS);
	CHECK((core1_gic_ack(&gic) & 0x3FFu) == US_GIC_ID_SPURIOUS);
}

int main(void)
{
	/* The GIC base offsets must not collide with what the driver assumes. */
	CHECK(US_GIC_ID_CORE1 == 32u + 40u);
	CHECK(US_GIC_ID_CORE0 == 32u + 41u);

	test_cpu_init();
	test_enable_spi();
	test_reject_edge_triggered_spi();
	test_icfgr_one_n_model();
	test_enable_ppi();
	test_ack_eoi();

	if (failures == 0) {
		printf("PASS core1_gic: 6 cases, ICDDCR never written, "
		       "ICFGR 1-N aware\n");
		return 0;
	}
	printf("FAILED core1_gic: %d assertion(s)\n", failures);
	return 1;
}
