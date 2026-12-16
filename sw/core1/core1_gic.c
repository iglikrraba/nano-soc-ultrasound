/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_gic.c - GIC-390 setup seen from CPU1.
 *
 * Everything here is either banked per CPU interface or a single-ID, write-1-
 * set register access. There is no read-modify-write of any shared distributor
 * word and no write to GICD_CTLR, so a bug in this file cannot disable an
 * interrupt that Core 0 owns.
 *
 * Level-sensitive trigger: the reset value of GICD_ICFGR for every SPI is 0,
 * which is level-sensitive, and that is what f2h_irq0 needs (the source is a
 * W1C status register, CONTRIBUTING.md #8). We do not program ICFGR for SPIs: the
 * register packs 16 IDs per word, so a read-modify-write would race Core 0
 * configuring a neighbouring SPI. Instead we read it back and refuse to
 * continue if it is edge-triggered, which turns a silent edge-triggered
 * misconfiguration into a boot-time error.
 *
 * Careful with the encoding. This is a Cortex-A9 (PL390), which implements the
 * **1-N model** for SPIs: bit 0 of every ICDICFR bit-pair is read-only 1. A
 * level-sensitive SPI therefore reads back 0b01 and an edge-triggered one
 * 0b11 - 0b00 never appears on real silicon, even though Linux writes 0 to
 * the whole word (drivers/irqchip/irq-gic-common.c, GICD_INT_ACTLOW_LVLTRIG).
 * The edge/level selector is bit 1 only, which is also the bit Linux's
 * gic_configure_irq() masks. Testing the whole pair against zero rejects a
 * correctly configured level-sensitive interrupt and deadlocks Core 1's boot
 * (docs/BENCH_LOG.md, G4).
 */
#include "core1_gic.h"

static inline uint32_t mmio_r32(uintptr_t addr)
{
	return *(volatile uint32_t *)addr;
}

static inline void mmio_w32(uintptr_t addr, uint32_t val)
{
	*(volatile uint32_t *)addr = val;
}

/*
 * GICD_IPRIORITYR and GICD_ITARGETSR are byte-accessible. Writing a byte
 * touches exactly one interrupt ID, which is the whole point: no RMW, no
 * clobbering a neighbour's priority or target.
 */
static inline void mmio_w8(uintptr_t addr, uint8_t val)
{
	*(volatile uint8_t *)addr = val;
}

static inline uint32_t gicd_icfgr_bits(uintptr_t gicd, uint32_t id)
{
	uint32_t word = mmio_r32(gicd + GICD_ICFGR + 4u * (id / 16u));

	return (word >> (2u * (id % 16u))) & 0x3u;
}

/* Bit 1 of an ICDICFR bit-pair: 1 = edge-triggered. Bit 0 is read-only 1 for
 * an SPI on the Cortex-A9 1-N model, so it must not take part in the test. */
#define GICD_ICFGR_EDGE 0x2u

void core1_gic_init_bases(struct core1_gic *gic, uintptr_t gicd, uintptr_t gicc)
{
	gic->gicd = gicd;
	gic->gicc = gicc;
}

void core1_gic_cpu_init(const struct core1_gic *gic)
{
	/*
	 * Banked registers only. GICC_CTLR bit 0 enables group 0 signalling for
	 * THIS CPU interface; the distributor's GICD_CTLR.EnableGrp0 was set by
	 * CPU0 during Linux GIC bring-up and is not ours to touch.
	 *
	 * PMR and BPR are also programmed by the FreeRTOS ARM_CA9 port before the
	 * first task starts (portCLEAR_INTERRUPT_MASK / xPortStartScheduler); the
	 * values here are the safe pre-scheduler state so an interrupt taken
	 * between vTaskStartScheduler() and the port's own setup is not lost.
	 */
	mmio_w32(gic->gicc + GICC_PMR, 0xFFu);   /* accept all priorities        */
	mmio_w32(gic->gicc + GICC_BPR, 0x00u);   /* lowest binary point: all 5
						  * priority bits preempt           */
	mmio_w32(gic->gicc + GICC_CTLR, 0x1u);   /* EnableGrp0                   */
}

/*
 * Returns 0 on success, -1 if the SPI is not level-sensitive (see the file
 * comment). No trigger-type write, no GICD_CTLR write.
 */
int core1_gic_enable_spi(const struct core1_gic *gic, uint32_t id,
			 uint8_t priority, uint8_t target)
{
	if (id < 32u || id > 1019u)
		return -2;              /* not an SPI */

	if ((gicd_icfgr_bits(gic->gicd, id) & GICD_ICFGR_EDGE) != 0u)
		return -1;              /* edge-triggered: wrong for f2h_irq0 */

	mmio_w8(gic->gicd + 0x400u + id, priority);      /* IPRIORITYR[id]       */
	mmio_w8(gic->gicd + 0x800u + id, target);        /* ITARGETSR[id]        */

	/* Write-1-to-set: a 0 bit leaves every other ID unchanged. */
	mmio_w32(gic->gicd + GICD_ISENABLER + 4u * core1_gic_word_index(id),
		 core1_gic_bit(id));

	return 0;
}

/* PPIs (16..31) have per-CPU priority, enable and trigger configuration, so an
 * RMW of ICFGR here cannot affect Core 0. */
void core1_gic_enable_ppi(const struct core1_gic *gic, uint32_t id,
			  uint8_t priority)
{
	uintptr_t icfgr;
	uint32_t shift;
	uint32_t word;

	if (id < 16u || id > 31u)
		return;

	icfgr = gic->gicd + GICD_ICFGR + 4u * (id / 16u);
	shift = 2u * (id % 16u);
	word = mmio_r32(icfgr);
	word &= ~(0x3u << shift);       /* level-sensitive (PPI is banked)      */
	mmio_w32(icfgr, word);

	mmio_w8(gic->gicd + 0x400u + id, priority);
	mmio_w32(gic->gicd + GICD_ISENABLER + 4u * core1_gic_word_index(id),
		 core1_gic_bit(id));
}

uint32_t core1_gic_ack(const struct core1_gic *gic)
{
	return mmio_r32(gic->gicc + GICC_IAR);
}

static inline void core1_dsb(void)
{
#if defined(__arm__) || defined(__aarch64__)
	__asm__ volatile("dsb" ::: "memory");
#else
	/* Host unit test: no architectural barrier exists, but keep the
	 * compiler from moving the register access across the call site. */
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

void core1_gic_eoi(const struct core1_gic *gic, uint32_t iar)
{
	/* Ordered before EOIR: every device access made by the handler must be
	 * complete before a level-sensitive interrupt is deactivated. */
	core1_dsb();
	/* Write back the whole IAR value: the CPU-ID field must be preserved. */
	mmio_w32(gic->gicc + GICC_EOIR, iar);
}
