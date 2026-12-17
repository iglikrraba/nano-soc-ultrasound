/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_gic.h - GIC-390 CPU1-side initialisation.
 *
 * The rule this module exists to enforce (CONTRIBUTING.md #8 / ADR-0002 #9):
 * Core 1 NEVER writes the distributor control register (ICDDCR, GICD_CTLR).
 * CPU0 owns distributor enable and the routing of every shared interrupt.
 * Core 1 only touches registers that are either banked per CPU or write-1-set
 * for a single ID, so it cannot disturb Core 0 by construction:
 *
 *   banked per CPU (safe for Core 1 to write)
 *     GICC_CTLR, GICC_PMR, GICC_BPR, GICC_IAR, GICC_EOIR
 *     GICD_ISENABLER0 / GICD_IPRIORITYR[0..15] (SGIs and PPIs)
 *
 *   one byte (or one bit) per interrupt ID, never read-modify-write
 *     GICD_ISENABLER<n>  write-1-to-set only
 *     GICD_ICFGR<n>      two bits per ID
 *     GICD_ITARGETSR<id> one byte per ID
 *
 * Base addresses: GICD 0xFFFED000 (4 KiB), GICC 0xFFFEC100 (256 B). Cited from
 * the TRM corpus: https://github.com/iglikrraba/nano-soc-ultrasound-datasheets/blob/main/docs/datasheets/cyclone-v-trm/09-cortex-a9-microprocessor-unit-subsystem.md
 * p.10-72, Table 10-16 (distributor 0xFFFED000-0xFFFEDFFF, CPU interface
 * 0xFFFEC100-0xFFFEC1FF), which agrees with linux-socfpga
 * arch/arm/boot/dts/intel/socfpga/socfpga.dtsi:49-55.
 */
#ifndef CORE1_GIC_H
#define CORE1_GIC_H

#include <stdint.h>

#define US_GICD_BASE            0xFFFED000u
#define US_GICC_BASE            0xFFFEC100u

/* GIC-390 implements 32 priority levels (5 bits), the same as the Zynq-7000
 * GIC that the FreeRTOS ARM_CA9 port is developed against, so portPRIORITY_SHIFT
 * is 3. The port's start-up configASSERT reads GICD_IPRIORITYR[0] back to
 * confirm this on the real part. */
#define US_GIC_PRIORITY_LEVELS  32u
#define US_GIC_PRIO_SHIFT       3u

/* Interrupt IDs, fixed by CONTRIBUTING.md #8: GIC ID = 32 + SPI number. */
#define US_GIC_ID_CORE1         72u     /* f2h_irq0[0] -> CPU1, SPI 40         */
#define US_GIC_ID_CORE0         73u     /* f2h_irq0[1] -> CPU0, SPI 41 (Linux) */
#define US_GIC_ID_PPI_TIMER     29u     /* Cortex-A9 private timer (PPI 29)    */
#define US_GIC_ID_SPURIOUS      1023u   /* ICCIAR value for "no interrupt"     */

/* Priority values. The GIC is priority-ordered: lower number = more urgent.
 *   SPI 72  = 0xC0 (192) -> >= configMAX_API_CALL_INTERRUPT_PRIORITY << 3, so
 *                          the handler may call FreeRTOS FromISR APIs.
 *   PPI 29  = 0xF0 (240) -> the tick runs at the lowest usable priority. */
#define US_GIC_PRIO_CORE1_IRQ   0xC0u
#define US_GIC_PRIO_TICK        0xF0u

/* Target byte: bit 0 = CPU0, bit 1 = CPU1. */
#define US_GIC_TARGET_CPU0      0x01u
#define US_GIC_TARGET_CPU1      0x02u

/* Distributor registers (offset from GICD). */
#define GICD_CTLR               0x000u
#define GICD_ISENABLER          0x100u
#define GICD_ICENABLER          0x180u
#define GICD_ICFGR              0xC00u

/* CPU interface registers (offset from GICC). */
#define GICC_CTLR               0x000u
#define GICC_PMR                0x004u
#define GICC_BPR                0x008u
#define GICC_IAR                0x00Cu
#define GICC_EOIR               0x010u

/*
 * Everything this module needs to know about the controller. Passing the
 * bases explicitly (instead of hard-coding them) is what lets the host unit
 * test drive the same code against a fake register file and prove the
 * "no ICDDCR write" invariant.
 */
struct core1_gic {
	uintptr_t gicd;
	uintptr_t gicc;
};

/* Fill in the Cyclone V HPS GIC bases. */
void core1_gic_init_bases(struct core1_gic *gic, uintptr_t gicd, uintptr_t gicc);

/* Per-CPU CPU interface enable. Writes GICC_* only - never GICD_CTLR. */
void core1_gic_cpu_init(const struct core1_gic *gic);

/* Configure + enable one SPI for Core 1. Level-sensitive, single-ID writes.
 * Returns 0, -1 if the SPI is not level-sensitive, -2 if id is not an SPI. */
int core1_gic_enable_spi(const struct core1_gic *gic, uint32_t id,
			 uint8_t priority, uint8_t target);

/* Configure + enable one PPI. GICD priorities/enables for IDs 0..31 and 16..31
 * (PPIs) are banked per CPU interface, so this cannot touch Core 0's view. */
void core1_gic_enable_ppi(const struct core1_gic *gic, uint32_t id,
			  uint8_t priority);

/*
 * Acknowledge. Returns the raw ICCIAR value: bits 12:10 are the CPU ID of the
 * acknowledging interface and bits 9:0 are the interrupt ID. The caller MUST
 * mask before dispatch:
 *
 *     uint32_t iar = core1_gic_ack(&gic);
 *     uint32_t id  = iar & 0x3FFu;
 *     if (id == US_GIC_ID_SPURIOUS)     // 1023: no interrupt was pending
 *             return;                   // no EOIR for a spurious read
 *     ... dispatch(id) ...
 *     core1_gic_eoi(&gic, iar);         // pass the raw value back
 *
 * ID 1023 is not an interrupt; treating it as one dispatches garbage. Pass the
 * whole raw value to core1_gic_eoi(), not just the masked ID.
 */
uint32_t core1_gic_ack(const struct core1_gic *gic);

/* End of interrupt. Includes a DSB before the EOIR write: the handler's device
 * accesses must be globally visible before the level-sensitive source is
 * deactivated, or the still-asserted line is taken again immediately. */
void core1_gic_eoi(const struct core1_gic *gic, uint32_t iar);

/* Number of 32-bit words needed for GICD_ISENABLER covering `id`. */
static inline uint32_t core1_gic_word_index(uint32_t id)
{
	return id / 32u;
}

static inline uint32_t core1_gic_bit(uint32_t id)
{
	return 1u << (id % 32u);
}

#endif /* CORE1_GIC_H */
