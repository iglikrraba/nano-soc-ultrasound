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
 * Size: `struct wall_tracker` holds the raw and smoothed 768-entry uint32
 * profiles (2 x 3 KiB) and is expected to live in .bss. It is never a stack
 * object, and the tracker never buffers a frame: a ROI is capped at
 * WT_MAX_READS accumulator reads.
 *
 * Race with the next frame: ACC_POOL is not banked (ADR-0003 #2). The fabric
 * starts the next frame right after FRAME_DONE, so the ROI read has to finish
 * before the fabric reaches the ROI's first depth row. Core 1 measures the
 * scan time and publishes it as `scan_us`; `wall_tracker_process` itself does
 * not know the fabric's row rate. The default ROI is small for exactly this
 * reason (about 4.6 k reads); WT_MAX_READS caps the worst case.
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
 */
#define WT_MAX_READS      32768u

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
} wall_result_t;

typedef struct {
	wall_roi_t roi;
	uint32_t timer_hz;

	/* Raw and smoothed depth profiles, WT_PROFILE_MAX entries each. */
	uint32_t profile[WT_PROFILE_MAX];
	uint32_t profile_smooth[WT_PROFILE_MAX];

	/* Frame timing (private timer counts down; deltas are last - now). */
	uint32_t last_ticks;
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
	uint32_t last_geometry_ticks;
	int32_t wall_vel_q6;
	int32_t lumen_vel_q6;
} wall_tracker_t;

/* Bounded by construction: 2 x 3 KiB profiles + ~100 B state, never a frame. */
US_STATIC_ASSERT(sizeof(wall_tracker_t) <= 8192u,
		 "wall_tracker_t must stay a small .bss object, not a frame buffer");

/* Fill a ROI with the documented defaults (see wall_tracker.c). */
void wall_tracker_defaults(wall_roi_t *roi);

/* Validate a ROI; the tracker keeps its previous configuration on error. */
int wall_tracker_configure(wall_tracker_t *wt, const wall_roi_t *roi);

/*
 * Initialise `wt` (zeroes it), applies `roi` or the defaults when roi is NULL,
 * and stores the private-timer frequency used for jitter and velocity.
 * Returns WT_OK or a WT_ERR_* from the ROI validation.
 */
int wall_tracker_init(wall_tracker_t *wt, const wall_roi_t *roi,
		      uint32_t timer_hz);

/* Number of accumulator words a ROI reads; also the TOO_LARGE gate. */
uint32_t wall_tracker_scan_cost(const wall_roi_t *roi);

/*
 * Process one compounded frame.
 *
 * acc        - base of ACC_POOL (Q28.4 int32), read as acc[z*stride + x]
 * acc_stride - WT_FRAME_STRIDE in production; a parameter so tests can use a
 *              cropped buffer
 * frame_seq  - FRAME_SEQ snapshot for this frame
 * now_ticks  - core1_tick_counter() taken *after* the interrupt; the counter
 *              counts down, so deltas are (previous - now)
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
			 uint32_t now_ticks,
			 wall_result_t *out);

#endif /* WALL_TRACKER_H */
