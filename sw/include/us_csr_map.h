/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * us_csr_map.h - fabric CSR map for the CPWC beamformer.
 *
 * Shared verbatim by:
 *   sw/core1/        (bare-metal, no libc, no Linux headers)
 *   sw/hps/driver/   (kernel module)
 *   sw/hps/app/      (user space)
 *
 * STATUS: PROPOSED. The fabric CSR block does not exist in RTL yet. This map
 * is an interface between fabric and software, so it needs an ADR (0003)
 * before any RTL implements it -- see AGENTS.md, "any change to an interface
 * ... needs an ADR". Until then this header is the single source of truth for
 * all three consumers so the driver, the app and Core 1 cannot drift apart.
 *
 * Register semantics that are locked by AGENTS.md / ADR-0002 and are not
 * negotiable here:
 *   - IRQ_STATUS is W1C and the GIC lines are LEVEL-SENSITIVE. Software drops
 *     the line by writing 1 to the bit; never edge-trigger.
 *   - IRQ_STATUS bit 0 is f2h_irq0[0] -> GIC 72 -> CPU1 (Core 1, FreeRTOS).
 *   - IRQ_STATUS bit 1 is f2h_irq0[1] -> GIC 73 -> CPU0 (Linux).
 *     GIC 72/73 are SPIs 40/41 (ID = 32 + SPI number).
 *   - Q formats: per-angle accumulator Q26.6, compounded Q28.4, pixel 8-bit
 *     at 0.235 dB/LSB (0.47 dB/LSB in debug mode).
 *
 * Base addresses are taken from the locked invariants (AGENTS.md #8, #9 and
 * ADR-0002 #6, #9). They are NOT yet cited from the Cyclone V TRM: the corpus
 * in docs/datasheets/ is empty in this worktree, so every address below is
 * flagged ADDR_TO_VERIFY and must be checked against the TRM before sign-off.
 */
#ifndef US_CSR_MAP_H
#define US_CSR_MAP_H

/* ------------------------------------------------------------------------- */
/* Addresses (ARM physical view).                                            */
/* ------------------------------------------------------------------------- */

/* HPS-to-FPGA lightweight bridge aperture. ADDR_TO_VERIFY (TRM). */
#define US_CSR_PHYS_BASE        0xFF200000u
#define US_CSR_SPAN             0x00010000u      /* 64 KiB allocated */

/* DDR3 as seen by the ARM cores. The DE0-Nano-SoC has 1 GiB at offset 0:
 * linux-socfpga arch/arm/boot/dts/intel/socfpga/socfpga_cyclone5_de0_nano_soc.dts:17
 * (`memory@0', reg = <0x0 0x40000000>). Note this is NOT 0xC0000000 - that is
 * the FPGA-to-HPS window, not DRAM. ADDR_TO_VERIFY against the TRM. */
#define US_DDR_CPU_BASE         0x00000000u
#define US_DDR_SIZE             0x40000000u      /* 1 GiB, memory@0            */

/*
 * Reserved-memory pools carved out of DDR3 for the three F2S masters. These
 * are `no-map` regions: the kernel never creates struct page for them, so the
 * pools are reached with ioremap_wc()/remap_pfn_range() and are never touched
 * by the page allocator. No cache coherency exists between the fabric and the
 * A9s (ADR-0002 #2), so every pool is mapped write-combining and the CPU owns
 * cache maintenance explicitly.
 *
 * Layout (contiguous, one 4 MiB carve-out):
 *   RF pool       5 angles x 1536 x 128 x int16 = 1,966,080 B, 64 B aligned
 *   acc pool      256 x 768 x int32            =   786,432 B
 *   pixel pool    256 x 768 x uint8            =   196,608 B
 */
#define US_POOL_PHYS_BASE       0x3F000000u      /* top 16 MiB of 1 GiB DDR3 */
#define US_POOL_SPAN            0x00400000u      /* 4 MiB */
#define US_POOL_RF_OFFSET       0x00000000u
#define US_POOL_RF_SIZE         0x001E0000u      /* 1,966,080 B exactly */
#define US_POOL_ACC_OFFSET      0x001E0000u      /* 64 B aligned */
#define US_POOL_ACC_SIZE        0x000C0000u      /* 786,432 B exactly */
#define US_POOL_PIXEL_OFFSET    0x002A0000u
#define US_POOL_PIXEL_SIZE      0x00030000u      /* 196,608 B exactly */

/* Core 1 private state, still inside the same carve-out so one reserved-memory
 * node covers every address the fabric and both cores need to agree on. Core 1
 * owns these; the driver only checks the magic. */
#define US_CORE1_L1_OFFSET      0x002D0000u      /* 16 KiB, 16 KiB aligned   */
#define US_CORE1_L1_SIZE        0x00004000u
#define US_CORE1_L2_OFFSET      0x002D4000u      /* 1 KiB, 1 KiB aligned     */
#define US_CORE1_L2_SIZE        0x00000400u
#define US_CORE1_SHARED_OFFSET  0x002E0000u      /* struct core1_shared      */
#define US_CORE1_SHARED_SIZE    0x00001000u
#define US_POOL_USED            (US_CORE1_SHARED_OFFSET + US_CORE1_SHARED_SIZE)

/* Geometry, locked by ADR-0002 #1. */
#define US_LATERAL_POSITIONS    256u
#define US_DEPTH_SAMPLES        768u
#define US_ELEMENTS             128u
#define US_SAMPLES_PER_CHANNEL  1536u
#define US_ANGLES_MAX           5u
#define US_RF_BYTES_PER_ANGLE   (US_SAMPLES_PER_CHANNEL * US_ELEMENTS * 2u) /* 393,216 */

/* ------------------------------------------------------------------------- */
/* CSR offsets within the aperture.                                          */
/* ------------------------------------------------------------------------- */
#define US_CSR_VERSION          0x000u  /* RO, 0xMMmmpp (major/minor/patch)   */
#define US_CSR_CONTROL          0x004u  /* RW                                  */
#define US_CSR_STATUS           0x008u  /* RO                                  */
#define US_CSR_IRQ_STATUS       0x00Cu  /* RW1C -- W1C, level-sensitive line   */
#define US_CSR_IRQ_ENABLE       0x010u  /* RW                                  */
#define US_CSR_N_PW             0x014u  /* RW, {1,3,5}                         */
#define US_CSR_FRAME_SEQ        0x018u  /* RO, completed compounded frames     */
#define US_CSR_ANGLE_SEQ        0x01Cu  /* RO, angle index in flight            */
#define US_CSR_ANGLE_TABLE      0x020u  /* RW, 5 x u32, Q1.15 rad, 0x020..0x030 */
#define US_CSR_GAIN_SHIFT       0x038u  /* RW, envelope pre-sqrt shift         */
#define US_CSR_LOG_MODE         0x03Cu  /* RW, 0 = 0.235 dB/LSB, 1 = 0.47      */
#define US_CSR_LATERAL          0x040u  /* RO, 256                             */
#define US_CSR_DEPTH            0x044u  /* RO, 768                             */
#define US_CSR_ELEMENTS         0x048u  /* RO, 128                             */
#define US_CSR_SAMPLES          0x04Cu  /* RO, 1536                            */
#define US_CSR_RF_POOL          0x050u  /* RW, physical address of RF pool     */
#define US_CSR_ACC_POOL         0x054u  /* RW, physical address of acc pool    */
#define US_CSR_PIXEL_POOL       0x058u  /* RW, physical address of pixel pool  */
#define US_CSR_FRAME_COUNT      0x05Cu  /* RO, monotonic frame counter         */
#define US_CSR_DROP_COUNT       0x060u  /* RW, host ingest drops, last frame   */
#define US_CSR_SCRATCH          0x064u  /* RW, liveness / W1C probe            */

/* CONTROL bits */
#define US_CTRL_ENABLE          (1u << 0)   /* release datapath                */
#define US_CTRL_SOFT_RESET      (1u << 1)   /* self-clearing                   */
#define US_CTRL_IRQ_GLOBAL_EN   (1u << 2)   /* master IRQ enable               */
#define US_CTRL_SINGLE_SHOT     (1u << 3)   /* one frame then halt             */

/* STATUS bits */
#define US_STATUS_BUSY          (1u << 0)
#define US_STATUS_IDLE          (1u << 1)
#define US_STATUS_TABLE_LOADED  (1u << 2)
#define US_STATUS_ACC_IN_DDR    (1u << 3)   /* BVALID barrier satisfied        */
#define US_STATUS_ERR_BVALID    (1u << 4)   /* barrier timeout, fatal          */

/* IRQ_STATUS / IRQ_ENABLE bits (W1C on STATUS) */
#define US_IRQ_FRAME_DONE_CORE1 (1u << 0)   /* f2h_irq0[0] -> GIC 72           */
#define US_IRQ_FRAME_DONE_CORE0 (1u << 1)   /* f2h_irq0[1] -> GIC 73           */
#define US_IRQ_ERROR            (1u << 2)
#define US_IRQ_ALL              0x7u

/* GIC wiring, locked by AGENTS.md #8. */
#define US_GIC_ID_CORE1         72u         /* SPI 40 */
#define US_GIC_ID_CORE0         73u         /* SPI 41 */

/* ------------------------------------------------------------------------- */
/* Fixed-point contract, locked by ADR-0002 #5 and cpcw-datapath.md.          */
/* ------------------------------------------------------------------------- */
#define US_Q_PER_ANGLE_FRAC     6   /* das_acc, int32 Q26.6                       */
#define US_Q_COMPOUNDED_FRAC    4   /* angle_acc, int32 Q28.4                     */
#define US_Q_RADIX_STEP         (US_Q_PER_ANGLE_FRAC - US_Q_COMPOUNDED_FRAC) /* 2 */
#define US_PIXEL_DB_PER_LSB_NUM 235 /* 0.235 dB/LSB -> 235 = 0.235 * 1000         */
#define US_PIXEL_DB_PER_LSB_DEN 1000
#define US_PIXEL_DB_PER_LSB_DBG 470 /* 0.47 dB/LSB debug mode                     */

#ifndef __ASSEMBLER__
#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#endif

/*
 * Accessors used by all three consumers. Core 1 passes the CSR base directly
 * (no Linux mapping layer); the kernel passes its ioremap() cookie. 32-bit
 * accesses only -- the fabric CSR block is a 32-bit AXI4-Lite slave.
 */
static inline uint32_t us_csr_read(uintptr_t base, uint32_t off)
{
	return *(volatile uint32_t *)(base + off);
}

static inline void us_csr_write(uintptr_t base, uint32_t off, uint32_t val)
{
	*(volatile uint32_t *)(base + off) = val;
}

/* W1C acknowledge. The single legal way to drop the level-sensitive GIC line. */
static inline void us_csr_irq_ack(uintptr_t base, uint32_t bits)
{
	us_csr_write(base, US_CSR_IRQ_STATUS, bits & US_IRQ_ALL);
}
#endif /* __ASSEMBLER__ */

#endif /* US_CSR_MAP_H */
