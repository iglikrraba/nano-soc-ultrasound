/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * us_csr_map.h - fabric CSR map for the CPWC beamformer.
 *
 * Shared verbatim by:
 *   sw/core1/        (bare-metal, no libc, no Linux headers)
 *   sw/hps/driver/   (kernel module)
 *   sw/hps/app/      (user space)
 *
 * STATUS: RATIFIED by docs/adr/0003-csr-map-and-wire-format.md. The fabric CSR
 * block does not exist in RTL yet, but this header is the ratified interface:
 * the RTL implements it as written, and changing an offset, a bit, a pool
 * offset or a struct in us_beamformer_uapi.h needs a superseding ADR.
 *
 * Register semantics that are locked by CONTRIBUTING.md / ADR-0002 / ADR-0003:
 *   - IRQ_STATUS is W1C and the GIC lines are LEVEL-SENSITIVE. Software drops
 *     the line by writing 1 to the bit; never edge-trigger.
 *   - IRQ_STATUS bit 0 is f2h_irq0[0] -> GIC 72 -> CPU1 (Core 1, FreeRTOS).
 *   - IRQ_STATUS bit 1 is f2h_irq0[1] -> GIC 73 -> CPU0 (Linux).
 *     GIC 72/73 are SPIs 40/41 (ID = 32 + SPI number).
 *   - IRQ_ENABLE is set/clear: write 1 to US_CSR_IRQ_ENABLE to set a bit, 1 to
 *     the same bit of US_CSR_IRQ_ENABLE_CLR to clear it, read US_CSR_IRQ_ENABLE
 *     for the mask. Never read-modify-write it: Core 1 and Core 0 own different
 *     bits and the pair is the reason they cannot race (ADR-0003 A5).
 *   - Q formats: per-angle accumulator Q26.6, compounded Q28.4, pixel 8-bit
 *     at 0.235 dB/LSB (0.47 dB/LSB in debug mode).
 *   - Steering coefficients are Q2.21 in ANGLE_COS_SIN (0x070..0x097); the
 *     kernel derives them from theta and enforces |theta| <= 21.0 deg. The
 *     fabric does not run a CORDIC. (ADR-0003 amendment 2026-11-19.) The
 *     fabric latches them, and LOG_MODE, at frame start (A4).
 *   - LOG_REF_PEAK (0x098) is the 1-frame-lagged log reference; FRAME_PEAK_ENV
 *     (0x09C) reports the frame's peak for the driver to re-arm it.
 *   - FRAME_SEQ is a *completed-frame count*, not the index of the frame in
 *     PIXEL_POOL: the sequencer increments it in FRAME_END, so the frame whose
 *     pixels have just landed is FRAME_SEQ - 1 and its bank is
 *     US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ). FRAME_SEQ == 0 means "no frame
 *     completed yet" and is never a readable bank. FRAME_COUNT is the
 *     free-running count. (ADR-0003 amendment 2026-11-24, defect C2.)
 *   - RF, ACC and PIXEL_POOL are double-buffered. The bank for the *next* frame
 *     is US_BANK_FROM_FRAME_SEQ(FRAME_SEQ); RF_POOL/PIXEL_POOL name it and are
 *     latched by the fabric at frame start, so a write cannot tear a frame
 *     already in flight. ACC_POOL always names ACC0 and the fabric derives the
 *     accumulator bank from the same parity (ADR-0003 A2).
 *   - N_PW is clamped to {1, 3, 5} by the fabric, so a write of 4/6/7 reads
 *     back as 3/5/5 and still produces a frame inside the 5-angle arena.
 *   - CONTROL.SOFT_RESET is a *drained* abort: it stops the frame, lets every
 *     AXI master leave the bus and returns the sequencer to IDLE without
 *     touching the datapath. Wait for STATUS.IDLE before arming again.
 *   - Only naturally aligned 32-bit accesses; no 64-bit registers, no read
 *     side effects. IRQ_STATUS and IRQ_ENABLE_CLR are the W1C registers; a
 *     burst (AxLEN != 0) is answered SLVERR and commits nothing.
 *
 * Every address below is cited from the Cyclone V TRM corpus in
 * https://github.com/iglikrraba/nano-soc-ultrasound-datasheets/blob/main/docs/datasheets/cyclone-v-trm/ (printed page numbers, see the citations at
 * each #define). The DE0-Nano-SoC's own MAC is EMAC1 at 0xFF702000, not EMAC0.
 */
#ifndef US_CSR_MAP_H
#define US_CSR_MAP_H

/* ------------------------------------------------------------------------- */
/* Addresses (ARM physical view).                                            */
/* ------------------------------------------------------------------------- */

/*
 * HPS-to-FPGA lightweight bridge aperture. TRM 01 p.2-17, Table 2-2
 * ("Lightweight FPGA slaves", 0xFF200000, 2 MB). We decode 64 KiB of it.
 * The bridge's own GPV registers at 0xFF400000 are a different region
 * (LWHPS2FPGAREGS, same page) and are not part of this map.
 */
#define US_CSR_PHYS_BASE        0xFF200000u
#define US_CSR_SPAN             0x00010000u      /* 64 KiB allocated */

/* DDR3 as seen by the ARM cores. The MPU sees DRAM from 0x00000000 with a
 * runtime-configurable SDRAM window (TRM 01 p.2-17, "SDRAM Address Space" and
 * "MPU Address Space"); the 1 GiB size is the board's (DE0-Nano-SoC manual
 * p.36, and memory@0 in socfpga_cyclone5_de0_nano_soc.dts). Note this is NOT
 * 0xC0000000 - that is the FPGA slaves region of the MPU map (TRM 01 p.2-17,
 * Table 2-2: 0xC0000000, 960 MB), not DRAM. */
#define US_DDR_CPU_BASE         0x00000000u
#define US_DDR_SIZE             0x40000000u      /* 1 GiB, memory@0            */

/* SoC addresses this stack also touches, cited so nobody re-guesses them:
 *   OCRAM        0xFFFF0000-0xFFFFFFFF  TRM 12 p.13-4, Table 13-1
 *   EMAC1        0xFF702000-0xFF703FFF  TRM 01 p.2-18 (EMAC0 is 0xFF700000);
 *                the DE0-Nano-SoC wires EMAC1 (KSZ9031RN, RGMII) as ethernet0,
 *                so the board's MAC is the 0xFF702000 instance.
 *   EMAC0        0xFF700000-0xFF701FFF  TRM 01 p.2-18, unused on this board
 */

/*
 * Reserved-memory pools carved out of DDR3 for the three F2S masters. These
 * are `no-map` regions: the kernel never creates struct page for them, so the
 * pools are reached with ioremap_wc()/remap_pfn_range() and are never touched
 * by the page allocator. No cache coherency exists between the fabric and the
 * A9s (ADR-0002 #2), so every pool is mapped write-combining and the CPU owns
 * cache maintenance explicitly.
 *
 * Layout (one 8 MiB carve-out at 0x3F000000; ADR-0003 #2, amended 2026-11-19):
 *
 *   0x000000  RF_A          5 x 1792 x 128 int16 = 2,293,760 B, 64 B aligned
 *   0x230000  RF_B          second RF bank, same size
 *   0x460000  ACC0          256 x 768 int32      =   786,432 B
 *   0x520000  PIX_A         256 x 768 uint8      =   196,608 B
 *   0x550000  PIX_B         second pixel bank, same size
 *   0x580000  Core1_L1_MMU  16 KiB, 16 KiB aligned
 *   0x584000  Core1_L2_MMU  1 KiB
 *   0x585000  Core1_shared  struct core1_shared, 4 KiB
 *   0x586000  ACC1          second accumulator bank, 786,432 B
 *   0x646000-0x7FFFFF       unused, inside the carve-out
 *
 * The fabric reads RF bank k, compounds into ACC bank k and writes PIX bank k
 * for frame index k, where k is the frame index, *not* the FRAME_SEQ read-back:
 * after frame k completes FRAME_SEQ reads k + 1. US_CSR_RF_POOL /
 * US_CSR_PIXEL_POOL therefore hold the base of the bank for the *next* frame
 * (= US_BANK_FROM_FRAME_SEQ(FRAME_SEQ)), and software programs them before every
 * arm. US_CSR_ACC_POOL always names ACC0: the fabric derives the accumulator
 * bank from the same FRAME_SEQ parity, so the accumulated compound of the frame
 * that just completed is at US_ACC_BANK_OFFSET(US_BANK_OF_COMPLETED_FRAME(
 * FRAME_SEQ)) (ADR-0003 amendment 2026-12-12, A2). The fabric samples all three
 * pool registers at frame start, so the bank switch is atomic with respect to a
 * frame (ADR-0003 amendment 2026-11-24).
 */
#define US_POOL_PHYS_BASE       0x3F000000u      /* inside the 1 GiB DDR3      */
#define US_POOL_SPAN            0x00800000u      /* 8 MiB                      */
#define US_BANK_COUNT           2u

/* Bank of the frame the fabric will run next: the frame index is the number of
 * frames already completed, i.e. FRAME_SEQ itself. Use this for RF_POOL and
 * PIXEL_POOL (and for the ingest bank the fabric is about to read). */
#define US_BANK_FROM_FRAME_SEQ(seq) ((seq) & (US_BANK_COUNT - 1u))

/* Bank of the frame that has just *completed*, i.e. the one a consumer may read
 * out of PIXEL_POOL. FRAME_SEQ is incremented in the sequencer's FRAME_END, so
 * it is one ahead of the frame it describes (defect C2, ADR-0003 amendment
 * 2026-11-24). FRAME_SEQ == 0 is invalid here: no frame has ever completed. */
#define US_BANK_OF_COMPLETED_FRAME(seq) \
	(((seq) - 1u) & (US_BANK_COUNT - 1u))

/* FRAME_SEQ sentinel values. 0 = nothing completed since reset; 1 = the first
 * completed frame, which is compressed against LOG_REF_PEAK = 0, saturates to
 * 255 and is a calibration frame to be discarded (defect C1). */
#define US_FRAME_SEQ_INVALID     0u
#define US_FRAME_SEQ_CALIBRATION 1u

#define US_POOL_RF_A_OFFSET     0x00000000u
#define US_POOL_RF_A_SIZE       0x00230000u      /* 2,293,760 B exactly        */
#define US_POOL_RF_B_OFFSET     0x00230000u
#define US_POOL_RF_B_SIZE       0x00230000u      /* exactly one RF bank        */
#define US_POOL_RF_BANK_BYTES   US_POOL_RF_A_SIZE
#define US_POOL_ACC_OFFSET      0x00460000u      /* ACC0, 64 B aligned         */
#define US_POOL_ACC_SIZE        0x000C0000u      /* 786,432 B exactly          */
#define US_POOL_ACC1_OFFSET     0x00586000u      /* ACC1, second acc bank      */
#define US_POOL_ACC1_SIZE       0x000C0000u
/* The accumulator banks are NOT adjacent: ACC1 sits after the pixel banks and
 * the Core 1 tables, so the stride is the distance between the two bases
 * (0x126000), not the size of one bank (0xC0000).  The fabric adds exactly this
 * to US_CSR_ACC_POOL for an odd FRAME_SEQ, and adding the bank size instead
 * lands inside PIX_A. */
#define US_POOL_ACC_BANK_BYTES \
	(US_POOL_ACC1_OFFSET - US_POOL_ACC_OFFSET) /* 0x126000, see A2 */
#define US_POOL_PIX_A_OFFSET    0x00520000u
#define US_POOL_PIX_A_SIZE      0x00030000u      /* 196,608 B exactly          */
#define US_POOL_PIX_B_OFFSET    0x00550000u
#define US_POOL_PIX_B_SIZE      0x00030000u      /* exactly one pixel bank     */
#define US_POOL_PIX_BANK_BYTES  US_POOL_PIX_A_SIZE

/* Core 1 private state, still inside the same carve-out so one reserved-memory
 * node covers every address the fabric and both cores need to agree on. Core 1
 * owns these; the driver only checks the magic. */
#define US_CORE1_L1_OFFSET      0x00580000u      /* 16 KiB, 16 KiB aligned     */
#define US_CORE1_L1_SIZE        0x00004000u
#define US_CORE1_L2_OFFSET      0x00584000u      /* 1 KiB, 1 KiB aligned       */
#define US_CORE1_L2_SIZE        0x00000400u
#define US_CORE1_SHARED_OFFSET  0x00585000u      /* struct core1_shared        */
#define US_CORE1_SHARED_SIZE    0x00001000u
#define US_POOL_ACC1_END        (US_POOL_ACC1_OFFSET + US_POOL_ACC1_SIZE)
#define US_POOL_USED            US_POOL_ACC1_END /* 0x646000                   */

/* Byte offset of an accumulator bank from US_CSR_ACC_POOL. The fabric derives
 * the same value from FRAME_SEQ at frame start (ADR-0003 amendment 2026-12-12,
 * A2), so a consumer never programs a bank and the fabric never has to be told
 * about one: read the completed frame's compound at
 * US_ACC_BANK_OFFSET(US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ)). */
#define US_ACC_BANK_OFFSET(bank) \
	((bank) ? US_POOL_ACC1_OFFSET - US_POOL_ACC_OFFSET : 0u)

/* Geometry, locked by ADR-0002 #1 and the ADR-0002 amendment: the fabric slice
 * is 1,792 samples (57.34 us, 11.5 % margin over the 1,538-sample worst case),
 * not the delivered 2,176 and not the pre-amendment 1,536. */
#define US_LATERAL_POSITIONS    256u
#define US_DEPTH_SAMPLES        768u
#define US_ELEMENTS             128u
#define US_SAMPLES_PER_CHANNEL  1792u
#define US_ANGLES_MAX           5u
#define US_RF_BYTES_PER_ANGLE   (US_SAMPLES_PER_CHANNEL * US_ELEMENTS * 2u) /* 458,752 */

/* ------------------------------------------------------------------------- */
/* CSR offsets within the aperture.                                          */
/* ------------------------------------------------------------------------- */
#define US_CSR_VERSION          0x000u  /* RO, 0xMMmmpp = 0x020100 (major 2)   */
#define US_CSR_VERSION_VALUE    0x020100u /* Q2.21 steering, log ref, banked ACC */
#define US_CSR_CONTROL          0x004u  /* RW                                  */
#define US_CSR_STATUS           0x008u  /* RO                                  */
#define US_CSR_IRQ_STATUS       0x00Cu  /* RW1C -- W1C, level-sensitive line   */
#define US_CSR_IRQ_ENABLE       0x010u  /* W1S, read = mask (see below)        */
#define US_CSR_N_PW             0x014u  /* RW, clamped to {1,3,5}              */
#define US_CSR_FRAME_SEQ        0x018u  /* RO, completed-frame count; the frame
                                         * in PIXEL_POOL is FRAME_SEQ - 1      */
#define US_CSR_ANGLE_SEQ        0x01Cu  /* RO, angle index in flight            */
#define US_CSR_ANGLE_TABLE      0x020u  /* RW, 5 x u32, Q1.15 rad, 0x020..0x033 */
#define US_CSR_ANGLE_TABLE_END  0x034u  /* first byte past ANGLE_TABLE         */
#define US_CSR_GAIN_SHIFT       0x038u  /* RW, envelope pre-sqrt shift         */
#define US_CSR_LOG_MODE         0x03Cu  /* RW, 0 = 0.235 dB/LSB, 1 = 0.47;
                                         * latched at frame start (A4)         */
#define US_CSR_LATERAL          0x040u  /* RO, 256                             */
#define US_CSR_DEPTH            0x044u  /* RO, 768                             */
#define US_CSR_ELEMENTS         0x048u  /* RO, 128                             */
#define US_CSR_SAMPLES          0x04Cu  /* RO, 1792 (n_ax, ADR-0002 amendment) */
#define US_CSR_RF_POOL          0x050u  /* RW, base of the RF bank for the next
                                         * frame; latched at frame start       */
#define US_CSR_ACC_POOL         0x054u  /* RW, base of ACC0; the fabric adds
                                         * (FRAME_SEQ & 1) * bank stride       */
#define US_CSR_PIXEL_POOL       0x058u  /* RW, base of the PIX bank for the
                                         * next frame; latched at frame start  */
#define US_CSR_FRAME_COUNT      0x05Cu  /* RO, monotonic completed-frame count */
#define US_CSR_DROP_COUNT       0x060u  /* RW, host ingest drops, last frame   */
#define US_CSR_SCRATCH          0x064u  /* RW, liveness / W1C probe            */
#define US_CSR_RESERVED_034     0x068u  /* RO, 0; 0x068..0x06F reserved        */
#define US_CSR_ANGLE_COS_SIN    0x070u  /* RW, 10 x i32 Q2.21, 0x070..0x097;
                                         * latched at frame start (A4)         */
#define US_CSR_LOG_REF_PEAK     0x098u  /* RW, 18-bit raw envelope peak        */
#define US_CSR_FRAME_PEAK_ENV   0x09Cu  /* RO, 18-bit raw envelope peak        */
#define US_CSR_IRQ_ENABLE_CLR   0x0A0u  /* W1C on the IRQ_ENABLE mask (A5)     */

/*
 * Both peak registers carry the raw 18-bit envelope magnitude (Q0, the
 * `env_mag` port of rtl/dsp/envelope.vhd) - not a UQ4.12 log2. The fabric
 * widens them to 18 bits and truncates a wider write, so user space must mask
 * before it writes and must never expect a wider readback.
 *
 * `FRAME_PEAK_ENV` is the max of `env_mag` over the frame's final angle.
 * `LOG_REF_PEAK` is the peak the *next* frame is compressed against, and 0
 * means "nothing has been latched yet" - it is not an in-frame fallback. The
 * first frame after START therefore runs with no 0 dB reference (its pixels
 * saturate) and is a calibration frame to be discarded; see
 * docs/BENCH_LOG.md, audit finding C1.
 */
#define US_PEAK_ENV_BITS        18u
#define US_PEAK_ENV_MASK        ((1u << US_PEAK_ENV_BITS) - 1u) /* 0x3FFFF */

/* ANGLE_COS_SIN is interleaved (cos, sin) per angle; the fabric does not derive
 * them. The Q1.15 ANGLE_TABLE is kept for logging/back-compat but is not what
 * the delay engine multiplies with. (ADR-0003 amendment, 2026-11-19.) */
#define US_CSR_ANGLE_COS(i)     (US_CSR_ANGLE_COS_SIN + 8u * (i))
#define US_CSR_ANGLE_SIN(i)     (US_CSR_ANGLE_COS_SIN + 8u * (i) + 4u)
#define US_TX_THETA_MAX_MDEG    21000   /* |theta| <= 21.0 deg, millidegrees    */

/* CONTROL bits */
#define US_CTRL_ENABLE          (1u << 0)   /* release datapath                */
#define US_CTRL_SOFT_RESET      (1u << 1)   /* self-clearing; drained abort:
					     * wait for STATUS.IDLE before
					     * arming again (ADR-0003 A3)      */
#define US_CTRL_IRQ_GLOBAL_EN   (1u << 2)   /* master IRQ enable               */
#define US_CTRL_SINGLE_SHOT     (1u << 3)   /* one frame then halt; a CONTROL  */
					    /* write re-arms exactly one frame  */

/* STATUS bits */
#define US_STATUS_BUSY          (1u << 0)
#define US_STATUS_IDLE          (1u << 1)
#define US_STATUS_TABLE_LOADED  (1u << 2)   /* all 10 ANGLE_COS_SIN words seen */
#define US_STATUS_ACC_IN_DDR    (1u << 3)   /* BVALID barrier satisfied        */
#define US_STATUS_ERR_BVALID    (1u << 4)   /* barrier timeout, fatal          */

/* IRQ_STATUS / IRQ_ENABLE bits (W1C on STATUS)
 *
 * IRQ_ENABLE is set/clear, not read-modify-write: write 1 to a bit of
 * US_CSR_IRQ_ENABLE to set it, write 1 to the same bit of
 * US_CSR_IRQ_ENABLE_CLR to clear it, read US_CSR_IRQ_ENABLE for the mask.
 * Core 1 sets bit 0 in its boot path, the driver sets bits 1-2 on probe and
 * clears them on unload, and neither can lose the other's bit to a lost
 * read-modify-write (ADR-0003 amendment 2026-12-12, A5). The driver's handler
 * clears bit 2 after the first ERROR because `cpcw_sequencer.err_r` is sticky
 * until a fabric soft reset. */
#define US_IRQ_FRAME_DONE_CORE1 (1u << 0)   /* f2h_irq0[0] -> GIC 72           */
#define US_IRQ_FRAME_DONE_CORE0 (1u << 1)   /* f2h_irq0[1] -> GIC 73           */
#define US_IRQ_ERROR            (1u << 2)
#define US_IRQ_ALL              0x7u

/* GIC wiring, locked by CONTRIBUTING.md #8 / ADR-0003 #1. ID = 32 + SPI number.
 * The distributor/CPU-interface bases belong to core1_gic.h (US_GICD_BASE /
 * US_GICC_BASE) so there is one definition; cited here only for completeness:
 * TRM 09 p.10-72, Table 10-16 (distributor 0xFFFED000, CPU interface
 * 0xFFFEC100). */
#define US_GIC_ID_CORE1         72u         /* SPI 40, f2h_irq0[0] */
#define US_GIC_ID_CORE0         73u         /* SPI 41, f2h_irq0[1] */

/* ------------------------------------------------------------------------- */
/* Fixed-point contract, locked by ADR-0002 #5 and docs/ARCHITECTURE.md.          */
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

/* Set/clear the enable mask without a read-modify-write. Each bit is owned by
 * exactly one core, and these two writes are the only legal way to change the
 * mask after reset (see IRQ_ENABLE in the preamble). */
static inline void us_csr_irq_enable_set(uintptr_t base, uint32_t bits)
{
	us_csr_write(base, US_CSR_IRQ_ENABLE, bits & US_IRQ_ALL);
}

static inline void us_csr_irq_enable_clr(uintptr_t base, uint32_t bits)
{
	us_csr_write(base, US_CSR_IRQ_ENABLE_CLR, bits & US_IRQ_ALL);
}
#endif /* __ASSEMBLER__ */

#endif /* US_CSR_MAP_H */
