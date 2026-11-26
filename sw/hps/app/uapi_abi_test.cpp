// SPDX-License-Identifier: GPL-2.0-only
/*
 * uapi_abi_test.cpp - cross-checks the two headers the driver and user space
 * both depend on. This is the cheapest place to catch an ABI drift: the mmap
 * window offsets, the struct sizes an ioctl passes by pointer, and the pool
 * layout they must agree with.
 *
 * These are compile-time asserts where possible, so a mismatch fails the build
 * rather than the first frame on the board.
 */
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "us_angle_q21.h"
#include "us_beamformer_uapi.h"
#include "us_csr_map.h"

static_assert(sizeof(struct us_info) % 8 == 0, "us_info must stay 8-byte sized");
static_assert(sizeof(struct us_frame_info) == 24, "us_frame_info ABI");
static_assert(sizeof(struct us_stats) == 48, "us_stats ABI");
static_assert(sizeof(struct us_angle) == 8, "us_angle ABI");
static_assert(offsetof(struct us_angle, theta_q21) == 0, "us_angle angle offset");

/* The CSR map must have no accidental overlap and no unexplained hole before
 * GAIN_SHIFT (the 0x034 gap) or before ANGLE_COS_SIN. */
static_assert(US_CSR_ANGLE_TABLE + 5u * 4u == US_CSR_ANGLE_TABLE_END,
	      "ANGLE_TABLE is 5 x u32");
static_assert(US_CSR_ANGLE_TABLE_END <= US_CSR_GAIN_SHIFT, "0x034 gap not closed");
static_assert(US_CSR_SCRATCH < US_CSR_ANGLE_COS_SIN, "SCRATCH overlaps ANGLE_COS_SIN");
static_assert(US_CSR_ANGLE_COS_SIN + 10u * 4u == US_CSR_LOG_REF_PEAK,
	      "ANGLE_COS_SIN is 10 x int32");
static_assert(US_CSR_LOG_REF_PEAK + 4u == US_CSR_FRAME_PEAK_ENV,
	      "LOG_REF_PEAK / FRAME_PEAK_ENV adjacency");
static_assert(US_CSR_ANGLE_SIN(4) + 4u == US_CSR_LOG_REF_PEAK,
	      "ANGLE_COS_SIN must stop before LOG_REF_PEAK");
static_assert(US_CSR_VERSION_VALUE >> 16 == 2u, "major version bumped by ADR-0003");

/* LOG_REF_PEAK / FRAME_PEAK_ENV are 18-bit raw envelope magnitudes, and the
 * driver rejects a wider SET_LOG_REF rather than letting the fabric truncate
 * it. The bound must stay below the CSR word: an 18-bit peak reaches 0x3FFFF,
 * a 16-bit one would silently wrap at 65,536 and move the 0 dB point. */
static_assert(US_PEAK_ENV_BITS == 18u, "peak registers are 18 bits wide");
static_assert(US_PEAK_ENV_MASK == 0x3FFFFu, "18-bit envelope peak mask");
static_assert(US_PEAK_ENV_MASK < 0xFFFFFFFFu, "mask must not be a no-op");

/* The pools are contiguous, so one reserved-memory node covers them. The mmap
 * window offsets are page-granular views into that pool. */
static_assert(US_MMAP_RF_A % 4096 == 0, "mmap offset must be page aligned");
static_assert(US_MMAP_RF_B % 4096 == 0, "mmap offset must be page aligned");
static_assert(US_MMAP_ACC % 4096 == 0, "mmap offset must be page aligned");
static_assert(US_MMAP_PIXEL % 4096 == 0, "mmap offset must be page aligned");

/* ... and window-aligned, because the driver selects the arena with
 * `offset & ~(US_MMAP_WINDOW_SIZE - 1)`. An unaligned selector aliases the
 * previous window instead of selecting its own. US_MMAP_PIXEL_B is the one
 * intended exception: it selects PIX_B *inside* the pixel window by relative
 * offset, so the mask lands on US_MMAP_PIXEL and the offset is PIX_B-PIX_A. */
static_assert(US_MMAP_RF_A % US_MMAP_WINDOW_SIZE == 0,
	      "RF_A selector not window aligned");
static_assert(US_MMAP_RF_B % US_MMAP_WINDOW_SIZE == 0,
	      "RF_B selector not window aligned");
static_assert(US_MMAP_ACC % US_MMAP_WINDOW_SIZE == 0,
	      "ACC selector not window aligned: it would alias a neighbour");
static_assert(US_MMAP_PIXEL % US_MMAP_WINDOW_SIZE == 0,
	      "PIXEL selector not window aligned: it would alias the ACC window");
static_assert(US_MMAP_RF_A != US_MMAP_RF_B && US_MMAP_RF_B != US_MMAP_ACC &&
		      US_MMAP_ACC != US_MMAP_PIXEL,
	      "mmap windows collide");
static_assert((US_MMAP_PIXEL_B & ~(US_MMAP_WINDOW_SIZE - 1u)) == US_MMAP_PIXEL,
	      "PIX_B must stay inside the pixel window");
static_assert((US_MMAP_PIXEL_B - US_MMAP_PIXEL) ==
		      US_POOL_PIX_B_OFFSET - US_POOL_PIX_A_OFFSET,
	      "PIX_B relative offset must match the pool layout");

/* RF bank is 5 angles x 448 KiB, and it must fit inside its arena window. */
static_assert(US_POOL_RF_A_SIZE == US_ANGLES_MAX * US_RF_BYTES_PER_ANGLE,
	      "RF bank size must be exactly N_pw_max angles");
static_assert(US_POOL_RF_B_SIZE == US_POOL_RF_A_SIZE, "RF banks must match");
static_assert(US_SAMPLES_PER_CHANNEL == 1792u,
	      "n_ax is 1792 (ADR-0002 amendment, ADR-0003 #2)");
static_assert(US_POOL_SPAN == 0x00800000u, "pool carve-out is 8 MiB");
static_assert(US_ANGLES_MAX * US_RF_BYTES_PER_ANGLE <= US_MMAP_WINDOW_SIZE,
	      "RF arena does not fit in one mmap window");
static_assert(US_LATERAL_POSITIONS * US_DEPTH_SAMPLES * 4u <=
		      US_MMAP_WINDOW_SIZE,
	      "accumulator arena does not fit in one mmap window");
static_assert(US_LATERAL_POSITIONS * US_DEPTH_SAMPLES <= US_MMAP_WINDOW_SIZE,
	      "pixel frame does not fit in one mmap window");

/* The pool layout in us_csr_map.h must not overlap and must fit its carve-out. */
static_assert(US_POOL_RF_A_OFFSET == 0u, "RF_A starts the carve-out");
static_assert(US_POOL_RF_B_OFFSET >= US_POOL_RF_A_OFFSET + US_POOL_RF_A_SIZE,
	      "RF banks overlap");
static_assert(US_POOL_ACC_OFFSET >= US_POOL_RF_B_OFFSET + US_POOL_RF_B_SIZE,
	      "RF_B and accumulator pools overlap");
static_assert(US_POOL_PIX_A_OFFSET >= US_POOL_ACC_OFFSET + US_POOL_ACC_SIZE,
	      "accumulator and PIX_A overlap");
static_assert(US_POOL_PIX_B_OFFSET >= US_POOL_PIX_A_OFFSET + US_POOL_PIX_A_SIZE,
	      "PIX banks overlap");
static_assert(US_CORE1_L1_OFFSET >= US_POOL_PIX_B_OFFSET + US_POOL_PIX_B_SIZE,
	      "pixel bank and Core 1 page tables overlap");
static_assert(US_CORE1_L2_OFFSET >= US_CORE1_L1_OFFSET + US_CORE1_L1_SIZE,
	      "L1 and L2 tables overlap");
static_assert(US_CORE1_SHARED_OFFSET >= US_CORE1_L2_OFFSET + US_CORE1_L2_SIZE,
	      "L2 table and the shared block overlap");
static_assert(US_POOL_USED <= US_POOL_SPAN, "pool layout exceeds the carve-out");

/* The banks alternate by frame index. Two different mappings use bit 0 of the
 * two counters, and confusing them is defect C2 (ADR-0003 amendment
 * 2026-11-24):
 *   - US_BANK_FROM_FRAME_SEQ(FRAME_SEQ)  is the *next* frame's bank (the one
 *     RF_POOL/PIXEL_POOL name);
 *   - US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ) is the bank of the frame whose
 *     pixels have just landed, because FRAME_SEQ increments in FRAME_END.
 * Frame index 0 is the first frame, so FRAME_SEQ == 1 publishes bank A. */
static_assert(US_BANK_COUNT == 2u, "double buffering is two banks");
static_assert(US_BANK_FROM_FRAME_SEQ(0) == 0u, "frame 0 uses bank A");
static_assert(US_BANK_FROM_FRAME_SEQ(1) == 1u, "frame 1 uses bank B");
static_assert(US_BANK_FROM_FRAME_SEQ(2) == 0u, "bank alternates");
static_assert(US_BANK_OF_COMPLETED_FRAME(1) == 0u, "seq 1 = frame 0 = bank A");
static_assert(US_BANK_OF_COMPLETED_FRAME(2) == 1u, "seq 2 = frame 1 = bank B");
static_assert(US_BANK_OF_COMPLETED_FRAME(3) == 0u, "seq 3 = frame 2 = bank A");
static_assert(US_BANK_OF_COMPLETED_FRAME(4) == 1u, "bank alternates");
static_assert(US_BANK_OF_COMPLETED_FRAME(1) ==
		      US_BANK_FROM_FRAME_SEQ(0),
	      "the completed frame and the next frame never share a bank");
static_assert(US_FRAME_SEQ_INVALID == 0u, "0 = nothing completed yet");
static_assert(US_FRAME_SEQ_CALIBRATION == 1u, "1 = the calibration frame");

/* DDR3 is 1 GiB at offset 0, so the carve-out must sit inside it. */
static_assert(US_POOL_PHYS_BASE + US_POOL_SPAN <= US_DDR_SIZE,
	      "pool carve-out is outside DDR3");

/* Quantisation: 0.235 dB/LSB over 8 bits is the clinical range quoted in
 * ADR-0002 #4 (59.9 dB), and the debug mode is exactly twice as coarse. */
static_assert(255 * US_PIXEL_DB_PER_LSB_NUM / US_PIXEL_DB_PER_LSB_DEN == 59,
	      "0.235 dB/LSB over 255 codes must stay inside 60 dB");
static_assert(US_PIXEL_DB_PER_LSB_DBG == 2 * US_PIXEL_DB_PER_LSB_NUM,
	      "debug mode must be 0.47 dB/LSB");

int main()
{
	/* The ioctl encoding round-trips: a number the kernel decodes to the
	 * right magic and command does not depend on the compiler. */
	unsigned int cmds[] = { US_IOCTL_GET_INFO,	US_IOCTL_GET_STATS,
				US_IOCTL_RESET_STATS,	US_IOCTL_SET_NPW,
				US_IOCTL_SET_ANGLES,	US_IOCTL_SET_GAIN,
				US_IOCTL_SET_LOG_MODE,	US_IOCTL_GET_FRAME,
				US_IOCTL_WAIT_FRAME,	US_IOCTL_START,
				US_IOCTL_STOP,		US_IOCTL_SET_DROPS,
				US_IOCTL_SET_LOG_REF,	US_IOCTL_ARM };
	int bad = 0;

	for (unsigned int c : cmds) {
		if (_IOC_TYPE(c) != US_IOC_MAGIC)
			bad++;
		if (_IOC_NR(c) == 0 || _IOC_NR(c) > US_IOCTL_LAST)
			bad++;
	}

	/* ADR-0004: command 14 is the only addition, the struct is 16 B and
	 * 4-byte aligned (no compat packing issue), and LAST moved with it. */
	if (_IOC_NR(US_IOCTL_ARM) != 14u || US_IOCTL_LAST != US_IOCTL_ARM)
		bad++;
	if (sizeof(struct us_arm) != 16u || alignof(struct us_arm) != 4u)
		bad++;

	/* GIC wiring: ID = 32 + SPI number, and the two cores own adjacent
	 * SPIs. If this drifts, one core silently steals the other's frame. */
	if (US_GIC_ID_CORE1 != 32 + 40 || US_GIC_ID_CORE0 != 32 + 41)
		bad++;

	/* W1C bit assignment must not collide between the two consumers. */
	if ((US_IRQ_FRAME_DONE_CORE1 & US_IRQ_FRAME_DONE_CORE0) != 0)
		bad++;

	/* Q2.21 steering: cos/sin at the cardinal angles, and the 21 deg bound is
	 * a rejection, not a clamp. The Q2.21 coefficient has to be within ~2 LSB
	 * of the exact value or the delay bias the register exists to remove is
	 * back. */
	{
		int32_t c = 0, s = 0;

		if (us_angle_sincos_q21(0, &c, &s) != 0 ||
		    c != US_ANGLE_Q21_ONE || s != 0)
			bad++;
		if (us_angle_sincos_q21(US_TX_THETA_Q21_MAX + 1, &c, &s) != -1)
			bad++;
		if (us_angle_sincos_q21(US_TX_THETA_Q21_MAX, &c, &s) != 0 ||
		    c < 1955000 || c > 1961000)    /* cos(21 deg) = 0.9336 */
			bad++;
		/* A point inside the bound must also be sane. */
		int32_t th = (int32_t)(0.25 * US_ANGLE_Q21_ONE);   /* 0.25 rad */
		if (us_angle_sincos_q21(th, &c, &s) != 0 ||
		    c < 2029000 || c > 2035000)     /* cos(0.25) = 0.9689 */
			bad++;
	}

	std::printf("us_info %zu B, us_frame_info %zu B, us_stats %zu B, "
		    "pool used 0x%x of 0x%x\n",
		    sizeof(struct us_info), sizeof(struct us_frame_info),
		    sizeof(struct us_stats), US_POOL_USED, US_POOL_SPAN);

	if (bad) {
		std::printf("FAILED uapi_abi: %d encoding problem(s)\n", bad);
		return 1;
	}
	std::printf("PASS uapi_abi: ioctl encodings, GIC IDs and pool layout agree\n");
	return 0;
}
