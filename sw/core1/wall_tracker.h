/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * wall_tracker.h - integer carotid lumen / wall tracker for Core 1.
 *
 * The tracker reads a *strip* of the compounded int32 accumulator
 * (`ACC_POOL`, Q28.4, 256 x 768, z-major: acc[z * 256 + x]) and never the
 * uint8 pixel frame. It builds a one-dimensional depth profile
 *
 *     profile[z] = mean over x in [x0, x1] of rms_5(acc[z*256 + x])
 *
 * The inner RMS runs over five depth samples, one carrier period at 7.8 MHz,
 * so the envelope is phase-insensitive. The fabric's log2 envelope runs after
 * the Hilbert on the final angle and is only available in PIXEL_POOL; the
 * tracker deliberately re-derives a linear envelope from the pre-log
 * accumulator so that (a) the wall peak is not compressed and (b) the 8-bit
 * display path is never a measurement input.
 *
 * The profile is smoothed by an odd box filter, the strongest peak in the
 * anterior (near) and posterior (far) depth windows is located, and the peak
 * position is refined to Q8 samples by a half-maximum centroid. Depth is
 * converted to Q10.6 mm: the 768-sample grid spans 5..35 mm, so one sample is
 * 2.5 Q10.6 LSB exactly.
 *
 * Everything is strictly integer: no float, no double, no libm call. The
 * Core 1 Makefile disassembles wall_tracker.o and refuses to link if a VFP or
 * NEON instruction appears; `sw/core1/test` additionally builds this file on
 * the host so the arithmetic can be checked without a board.
 *
 * Read cost, and why the strip is read in 32-byte lines:
 *
 *   ACC_POOL is non-cacheable (fabric-written, no coherency), so every read is
 *   a bus transaction and a single 32-bit load pays the full round trip. The
 *   profile builder therefore fetches one 8-word line per load on ARM
 *   (`ldmia`) and derives the selected columns from the line buffer. On the
 *   default 4-line strip that is 4 transactions per row instead of 16. The
 *   layout is chosen at run time from a boot-time measurement of both
 *   patterns (`wall_tracker_set_read_cost`), so a platform where the line read
 *   does not merge falls back to single-word loads instead of getting slower.
 *
 * Size: `struct wall_tracker` holds the raw and smoothed 768-entry uint32
 * profiles (2 x 3 KiB), a 5-row x 32-column square window (896 B) and ~100 B of
 * state, so it stays a small .bss object and never buffers a frame. A ROI is
 * capped at WT_MAX_READS accumulator words and at WT_MAX_COLS columns.
 *
 * Race with the next frame: ACC_POOL is not banked (ADR-0003 #2). The fabric
 * starts the next frame right after FRAME_DONE, so the ROI read has to finish
 * before the fabric reaches the ROI's first depth row. The profile builder
 * reads a two-row apron (z0 - 2 .. z1 + 2), so that first row is z0 - 2, which
 * the fabric rewrites WT_GUARD_US(z0 - 2) after FRAME_DONE. `wall_tracker_fits()`
 * checks a candidate ROI against that budget using the measured per-load cost,
 * and `wall_tracker_process` reports the elapsed scan in `scan_us` so a late
 * read is visible instead of silent.
 */
#ifndef WALL_TRACKER_H
#define WALL_TRACKER_H

#include <stdint.h>

#include "us_csr_map.h"
#include "us_display_proto.h"

#define WT_FRAME_STRIDE   US_LATERAL_POSITIONS   /* 256, z-major      */
#define WT_FRAME_DEPTH    US_DEPTH_SAMPLES       /* 768                */
#define WT_PROFILE_MAX    WT_FRAME_DEPTH

/*
 * Hard cap on accumulator reads per frame. This is what keeps the tracker out
 * of the "buffer the whole frame" trap and bounds the post-FRAME_DONE race:
 * 32,768 x 4 B reads is at most 128 KiB of uncached traffic, versus 768 KiB
 * for the full frame. A ROI wider or deeper than this is rejected at
 * configuration time instead of silently taking milliseconds.
 *
 * It is a *contract* bound (the mailbox's TOO_LARGE), not a performance
 * bound: wall_tracker_fits() is the budget check that depends on the measured
 * read cost and on the ROI's own depth.
 */
#define WT_MAX_READS      32768u

/* A strip is at most 32 selected columns and 8 aligned lines wide. Four lines
 * is the default (32 px = 4.8 mm); eight allows a 64-px strip with xstep 1. */
#define WT_MAX_COLS       32u
#define WT_MAX_LINES      8u

/* Fabric race model, in microseconds after FRAME_DONE.
 *
 * The sequencer emits one pixel every 8 clocks at 100 MHz, so a 256-pixel row
 * takes 20.48 us and the fabric *re-writes* row z at WT_GUARD_ROW_US * z after
 * the frame enters DAS, plus the pipeline-start allowance. The tracker reads
 * rows in increasing z, so what matters is that it sweeps *faster* than the
 * fabric, not that the whole scan is short: reading row z at time t_r(z) is
 * safe while t_r(z) < t_f(z). Both terms grow with z, so the scan can be
 * milliseconds long as long as its per-row time is below the fabric's.
 *
 * A ROI also has to start before the fabric reaches the first row it reads,
 * z0 - 2 (the profile builder's leading apron), which bounds how deep the ROI
 * may begin: WT_WAKE_US covers the IRQ, the semaphore wake and the first four
 * lines. */
#define WT_GUARD_START_US 200u
#define WT_GUARD_ROW_US   20u
#define WT_GUARD_US(z0) \
	(WT_GUARD_START_US + (uint32_t)(z0) * WT_GUARD_ROW_US)
#define WT_WAKE_US        500u

/* Per-sample compute cost, ns, for wall_tracker_fits(). Measured, not
 * guessed: `wall_tracker_process` retires 2.65 M ARM instructions for the
 * 5,520-sample carotid ROI (qemu -one-insn-per-tb over the target object),
 * i.e. ~480 instructions per sample, at ~0.8 IPC on the 925 MHz A9. */
#define WT_NS_PER_SAMPLE  700u

/* Same shape as the ROI mailbox in us_display_proto.h, with validation. */
typedef struct {
	uint16_t x0;       /* inclusive lateral pixel, 0..255            */
	uint16_t x1;
	uint16_t z0;       /* inclusive depth pixel, 0..767              */
	uint16_t z1;
	uint16_t ant0;     /* anterior (near) wall search window, z range */
	uint16_t ant1;
	uint16_t post0;    /* posterior (far) wall search window          */
	uint16_t post1;
	uint16_t min_span; /* accepted lumen, in depth samples            */
	uint16_t max_span;
	uint16_t min_contrast_q8; /* peak/mean gate, Q8.0: 0..~1023     */
	uint8_t xstep;     /* lateral decimation, 1..16                  */
	uint8_t smooth;    /* odd depth box-filter taps, 1..15           */
	uint16_t reserved; /* write 0                                    */
} wall_roi_t;

/* wall_tracker_configure() return codes; match US_TRACK_CFG_* above. */
#define WT_OK              0
#define WT_ERR_BAD_MAGIC   1
#define WT_ERR_BOUNDS      2
#define WT_ERR_WINDOW      3
#define WT_ERR_SPAN        4
#define WT_ERR_SMOOTH      5
#define WT_ERR_TOO_LARGE   6

/* The mailbox status codes are the same numbers; keep them honest. */
US_STATIC_ASSERT(WT_ERR_BAD_MAGIC == US_TRACK_CFG_BAD_MAGIC, "status drift");
US_STATIC_ASSERT(WT_ERR_BOUNDS == US_TRACK_CFG_BAD_BOUNDS, "status drift");
US_STATIC_ASSERT(WT_ERR_WINDOW == US_TRACK_CFG_BAD_WINDOW, "status drift");
US_STATIC_ASSERT(WT_ERR_SPAN == US_TRACK_CFG_BAD_SPAN, "status drift");
US_STATIC_ASSERT(WT_ERR_SMOOTH == US_TRACK_CFG_BAD_SMOOTH, "status drift");
US_STATIC_ASSERT(WT_ERR_TOO_LARGE == US_TRACK_CFG_TOO_LARGE, "status drift");

typedef struct {
	uint32_t frame_seq;
	uint32_t flags;            /* US_TRACK_FLAG_*                    */
	uint16_t ant_z;            /* integer depth index of the peak    */
	uint16_t post_z;
	uint16_t span;             /* integer samples, post_z - ant_z    */
	uint16_t reserved;
	int32_t diameter_q6;       /* Q10.6 mm                           */
	int32_t ant_depth_q6;      /* Q10.6 mm, includes the 5 mm origin */
	int32_t post_depth_q6;     /* Q10.6 mm                           */
	int32_t wall_vel_q6;       /* Q10.6 mm/s, anterior wall          */
	int32_t lumen_vel_q6;      /* Q10.6 mm/s, diameter rate          */
	uint32_t quality_q8;       /* 0..255 contrast                    */
	uint32_t ant_peak;         /* RMS envelope at the peak, Q28.4    */
	uint32_t post_peak;
	uint32_t noise_floor;      /* profile mean over the ROI          */
	uint32_t jitter_us_last;   /* |interval - EMA|, microseconds      */
	uint32_t jitter_us_mean;   /* 1/4 IIR of |interval - EMA|         */
	uint32_t jitter_us_max;
	uint32_t interval_us_last;
	uint32_t frames_tracked;
	uint32_t frames_missed;
	uint32_t scan_us;          /* filled by the caller after process */
	uint32_t total_us;         /* filled by the caller: IRQ -> publish */
	uint32_t period_us;        /* filled by the caller: frame interval  */
} wall_result_t;

typedef struct {
	wall_roi_t roi;
	uint32_t timer_hz;

	/* Raw and smoothed depth profiles, WT_PROFILE_MAX entries each. */
	uint32_t profile[WT_PROFILE_MAX];
	uint32_t profile_smooth[WT_PROFILE_MAX];

	/* 5-row square window, one entry per selected column. col_sq is 64-bit
	 * because five squared samples reach 2^42 (wt_square clamps at 2^20). */
	uint64_t col_sq[WT_MAX_COLS];
	int32_t ring[5][WT_MAX_COLS];

	/* Precomputed column -> (line, word) map and the compact list of
	 * lines that actually contain a selected column. */
	uint8_t col_word[WT_MAX_COLS];
	uint16_t load_off[WT_MAX_LINES];  /* word offset from the aligned base */
	uint8_t load_xi0[WT_MAX_LINES];
	uint8_t load_xi1[WT_MAX_LINES];
	uint8_t nload;
	uint8_t cols;
	uint8_t lines_ok;	/* the probe verified the line reader        */
	uint8_t use_lines;	/* the choice for the current ROI            */

	/* Measured non-cacheable read cost, ns per operation, 0 = unknown. */
	uint32_t ns_word;
	uint32_t ns_line;

	/* Frame timing (global timer, 64-bit up-counter; deltas are now-last). */
	uint64_t last_ticks;
	uint32_t have_last_ticks;
	uint32_t interval_us_ema;
	uint32_t jitter_us_ema;
	uint32_t jitter_us_max;

	/* Frame sequence / drop accounting. */
	uint32_t last_seq;
	uint32_t have_last_seq;
	uint32_t frames_tracked;
	uint32_t frames_missed;

	/* Last valid geometry, for velocity and holdover. */
	uint32_t have_last_geometry;
	int32_t last_ant_depth_q6;
	int32_t last_post_depth_q6;
	int32_t last_diam_q6;
	uint32_t last_ant_z;
	uint32_t last_post_z;
	uint64_t last_geometry_ticks;
	int32_t wall_vel_q6;
	int32_t lumen_vel_q6;
} wall_tracker_t;

/* Bounded by construction: 2 x 3 KiB profiles + 896 B window + ~200 B state. */
US_STATIC_ASSERT(sizeof(wall_tracker_t) <= 8192u,
		 "wall_tracker_t must stay a small .bss object, not a frame buffer");

/* Fill a ROI with the documented generic defaults: a 32 x 289 strip over
 * 8.75..20.0 mm, i.e. the near field of the PICMUS-style phantom. */
void wall_tracker_defaults(wall_roi_t *roi);

/*
 * The carotid defaults, measured on the real acquisition: the
 * tue-carotid `7_long_bifur` lumen sits at ~11.2..13.3 mm with the anterior
 * wall at ~10.3-11.0 mm and a much brighter posterior wall at ~14.3-14.4 mm
 * on the fabric grid (z = (mm - 5) / 0.0390625). These are the `--align-t0`
 * (default since 2026-11-26) positions; alignment moves the posterior wall
 * ~0.5 mm deeper than the unaligned stream. The ROI is 10.3..16.5 mm,
 * z0 = 135, which leaves WT_GUARD_US(135) = 2.9 ms of fabric-race budget for
 * the ~2.57 ms scan. The earlier 17.5..29.2 mm ROI was below the anatomy and
 * is what produced LOW_CONTRAST on silicon (journal 2026-11-26).
 */
void wall_tracker_carotid_defaults(wall_roi_t *roi);

/* Validate a ROI; the tracker keeps its previous configuration on error. */
int wall_tracker_configure(wall_tracker_t *wt, const wall_roi_t *roi);

/*
 * Initialise `wt` (zeroes it), applies `roi` or the generic defaults when roi
 * is NULL, and stores the global-timer frequency used for jitter and velocity.
 * Returns WT_OK or a WT_ERR_* from the ROI validation.
 */
int wall_tracker_init(wall_tracker_t *wt, const wall_roi_t *roi,
		      uint32_t timer_hz);

/* Number of accumulator words a ROI reads; also the TOO_LARGE gate. */
uint32_t wall_tracker_scan_cost(const wall_roi_t *roi);

/* Number of uncached loads the profile builder issues for a ROI with the
 * current read mode (line loads when use_lines, else one per word). */
uint32_t wall_tracker_scan_loads(const wall_tracker_t *wt,
				 const wall_roi_t *roi);

/*
 * Record what the boot probe measured: ns per single-word load and ns per
 * aligned 8-word line load, plus whether the line reader was verified to
 * return the same words. With no measurement (0, 0) the tracker keeps the
 * single-word mode and wall_tracker_fits() cannot price a ROI, so mailbox
 * reconfiguration is refused rather than guessed.
 *
 * The mode is chosen per ROI: line loads win when
 * nload * rows * ns_line < cols * rows * ns_word, i.e. when one 32-byte burst
 * replaces enough single-word round trips. A ROI where that is not true (or
 * where the line reader failed its self-check) runs on plain loads.
 */
void wall_tracker_set_read_cost(wall_tracker_t *wt, uint32_t ns_word,
				uint32_t ns_line, int use_lines);

/* Estimated cost of one scan of `roi`, microseconds (read + compute). */
uint32_t wall_tracker_estimate_us(const wall_tracker_t *wt,
				  const wall_roi_t *roi);

/*
 * 1 when `roi` is valid, costs no more than WT_MAX_READS, starts before the
 * fabric reaches roi->z0, and sweeps rows faster than the fabric re-writes
 * them (80 % of WT_GUARD_ROW_US). This is the mailbox gate: a ROI that cannot
 * be read before the next frame overwrites it is refused (TOO_LARGE) instead
 * of making Core 1 miss two frames out of three.
 */
int wall_tracker_fits(const wall_tracker_t *wt, const wall_roi_t *roi);

/*
 * Read one aligned 8-word line. Exposed so the boot probe can time and verify
 * it against eight single-word loads. The address must be 32-byte aligned;
 * ACC_POOL rows are 1 KiB apart and the base is 8-word aligned, so every line
 * the profile builder asks for is.
 */
void wall_tracker_read_line(void *dst, const volatile int32_t *src);

/*
 * Process one compounded frame.
 *
 * acc        - base of ACC_POOL (Q28.4 int32), read as acc[z*stride + x]
 * acc_stride - WT_FRAME_STRIDE in production; a parameter so tests can use a
 *              cropped buffer
 * frame_seq  - FRAME_SEQ snapshot for this frame. It is the fabric's 16-bit
 *              completed-frame count (0..65535, ADR-0003 §6), so the tracker
 *              masks duplicates and gaps to 16 bits.
 * now_ticks  - core1_gtimer_ticks() taken *after* the interrupt; the global
 *              timer counts up, so deltas are (now - previous)
 * out        - always fully written
 *
 * Returns 0 when a valid lumen was measured, 1 when the frame produced no
 * valid wall pair (holdover / low contrast / duplicate), -1 on bad arguments.
 * `out->scan_us` is left at 0 for the caller to fill in; it is not something
 * this function can measure portably.
 */
int wall_tracker_process(wall_tracker_t *wt,
			 const volatile int32_t *acc,
			 uint32_t acc_stride,
			 uint32_t frame_seq,
			 uint64_t now_ticks,
			 wall_result_t *out);

#endif /* WALL_TRACKER_H */
