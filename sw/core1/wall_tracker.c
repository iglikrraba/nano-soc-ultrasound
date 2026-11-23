/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * wall_tracker.c - strictly integer carotid lumen / wall tracker.
 *
 * Pipeline, once per FRAME_DONE:
 *
 *   1. Rectify and laterally average the ROI strip of ACC_POOL (Q28.4):
 *        profile[z] = mean_x |acc[z][x]|
 *      The lateral mean is the speckle average; the rectified RF is the
 *      envelope proxy (the log-compressed PIXEL_POOL is deliberately not
 *      read).
 *   2. Smooth the profile with an odd box filter. At 39.06 um per sample a
 *      7-tap window is 0.27 mm, i.e. 2.7 carrier periods at 7.8 MHz, which
 *      removes the rectified-carrier ripple without moving the wall.
 *   3. Find the strongest sample in the anterior (near) and posterior (far)
 *      search windows.
 *   4. Refine each peak to Q8 samples with a half-maximum centroid. This is
 *      the part that keeps wall motion smooth: an integer peak would quantise
 *      depth to 39 um, which at 1 um/s of wall velocity is a visible staircase.
 *   5. Convert Q8 sample positions to Q10.6 mm. The grid is 5..35 mm over 768
 *      samples, so one sample is exactly 2.5 Q10.6 LSB:
 *        depth_q6 = 5*64 + (z_q8 * 5 + 256) >> 9
 *      and the lumen diameter is the difference of two such depths, which
 *      cancels the 5 mm origin.
 *   6. Difference against the previous valid frame to get wall and diameter
 *      velocity in Q10.6 mm/s, using the private timer for the interval.
 *   7. Track arrival jitter and FRAME_SEQ gaps. A gap is exact (the fabric
 *      counter is monotonic), so a missing frame is a counted event, not a
 *      heuristic threshold on the interval.
 *
 * All intermediate arithmetic is 32/64-bit integer. The host unit test feeds a
 * synthetic cardiac cycle, and the target build disassembles this object and
 * fails on any VFP/NEON instruction.
 */
#include "wall_tracker.h"

/* ------------------------------------------------------------------------- */
/* Small helpers                                                             */
/* ------------------------------------------------------------------------- */
/*
 * Integer square root, digit by digit. Used once per output sample per ROI
 * column, so it has to be cheap rather than clever: 32 shifts, no divide, no
 * floating point, no libm.
 */
static uint32_t wt_isqrt(uint64_t n)
{
	uint64_t root = 0u;
	uint64_t rem = 0u;
	int i;

	for (i = 31; i >= 0; i--) {
		root <<= 1;
		rem = (rem << 2) | ((n >> (unsigned)(2 * i)) & 3u);
		if (root < rem) {
			rem -= root + 1u;
			root += 2u;
		}
	}
	return (uint32_t)(root >> 1);
}

static void wt_zero(void *p, uint32_t n)
{
	/* Volatile on purpose: with -mfpu=neon GCC turns a plain zero loop over
	 * a 6 KiB struct into vldr/vst1.64 pairs, which is exactly the VFP/NEON
	 * footprint this file promises not to have (and the Makefile checks).
	 * Six kilobytes of byte stores at boot cost nothing. */
	volatile uint8_t *b = (volatile uint8_t *)p;

	while (n-- != 0u)
		*b++ = 0u;
}

/* |v| as an unsigned magnitude; INT32_MIN saturates instead of overflowing. */
static uint32_t wt_mag(int32_t v)
{
	if (v < 0) {
		if (v == INT32_MIN)
			return 0x7FFFFFFFu;
		return (uint32_t)(-v);
	}
	return (uint32_t)v;
}

/*
 * |v|^2 with a 2^20 clamp. A clinical ACC peak is ~2^17 (77,734 Q28.4); the
 * clamp is 8x above that and exists so a corrupt frame cannot overflow the
 * 64-bit window sum. It is a saturation, not a signal-path gain.
 */
static uint64_t wt_square(int32_t v)
{
	uint32_t m = wt_mag(v);

	if (m > (1u << 20))
		m = 1u << 20;
	return (uint64_t)m * (uint64_t)m;
}
static int32_t wt_clamp_i64(int64_t v)
{
	if (v > 2147483647LL)
		return 2147483647;
	if (v < -2147483648LL)
		return -2147483647 - 1;
	return (int32_t)v;
}

static uint32_t wt_abs_diff_u32(uint32_t a, uint32_t b)
{
	return a > b ? a - b : b - a;
}

/* Depth of a Q8 sample position, in Q10.6 mm, including the 5 mm origin. */
static int32_t wt_depth_q6(uint32_t z_q8)
{
	int64_t v = ((int64_t)z_q8 * US_Q6_DEPTH_STEP_NUM +
		     (US_Q6_DEPTH_STEP_DEN * 128)) /
		    (US_Q6_DEPTH_STEP_DEN * 256);

	return (int32_t)(US_Q6_GRID_ORIGIN + v);
}

/* ------------------------------------------------------------------------- */
/* ROI validation                                                            */
/* ------------------------------------------------------------------------- */
void wall_tracker_defaults(wall_roi_t *roi)
{
	roi->x0 = 112u;		/* 32 px = 4.8 mm, enough speckle to average */
	roi->x1 = 143u;
	roi->z0 = 96u;		/* 8.75 mm                                   */
	roi->z1 = 384u;		/* 20.0 mm                                   */
	roi->ant0 = 96u;
	roi->ant1 = 200u;
	roi->post0 = 280u;
	roi->post1 = 384u;
	roi->min_span = 24u;	/* 0.94 mm, rejects a merged wall pair      */
	roi->max_span = 288u;	/* 11.25 mm, the whole ROI depth span       */
	roi->min_contrast_q8 = 320u; /* peak >= 1.25 x profile mean         */
	roi->xstep = 2u;
	roi->smooth = 7u;
	roi->reserved = 0u;
}

uint32_t wall_tracker_scan_cost(const wall_roi_t *roi)
{
	uint32_t cols;
	uint32_t rows;

	if (roi == 0 || roi->xstep == 0u || roi->x1 < roi->x0 ||
	    roi->z1 < roi->z0)
		return 0u;

	cols = (uint32_t)(roi->x1 - roi->x0) / roi->xstep + 1u;
	rows = (uint32_t)(roi->z1 - roi->z0) + 1u;
	/* +4: the 5-sample RMS window reads two rows before z0 and two after
	 * z1, so the cost is rows + 4 per column, not rows. */
	return cols * (rows + 4u);
}

int wall_tracker_configure(wall_tracker_t *wt, const wall_roi_t *roi)
{
	uint32_t cost;

	if (wt == 0 || roi == 0)
		return WT_ERR_BAD_MAGIC;

	if (roi->x1 >= WT_FRAME_STRIDE || roi->x0 > roi->x1)
		return WT_ERR_BOUNDS;
	if (roi->z1 >= WT_FRAME_DEPTH || roi->z0 > roi->z1)
		return WT_ERR_BOUNDS;
	if (roi->xstep == 0u || roi->xstep > 16u)
		return WT_ERR_BOUNDS;

	if ((roi->smooth & 1u) == 0u || roi->smooth > 15u)
		return WT_ERR_SMOOTH;

	if (roi->ant0 < roi->z0 || roi->ant1 > roi->z1 ||
	    roi->ant0 > roi->ant1)
		return WT_ERR_WINDOW;
	if (roi->post0 < roi->z0 || roi->post1 > roi->z1 ||
	    roi->post0 > roi->post1)
		return WT_ERR_WINDOW;
	/* Anterior and posterior must be distinct, ordered windows: the whole
	 * point is that one peak cannot satisfy both. */
	if (roi->ant1 >= roi->post0)
		return WT_ERR_WINDOW;

	if (roi->min_span == 0u || roi->min_span > roi->max_span)
		return WT_ERR_SPAN;
	if (roi->max_span > (uint16_t)(roi->z1 - roi->z0))
		return WT_ERR_SPAN;

	cost = wall_tracker_scan_cost(roi);
	if (cost == 0u || cost > WT_MAX_READS)
		return WT_ERR_TOO_LARGE;

	wt->roi = *roi;
	return WT_OK;
}

int wall_tracker_init(wall_tracker_t *wt, const wall_roi_t *roi,
		      uint32_t timer_hz)
{
	wall_roi_t defaults;
	int rc;

	if (wt == 0)
		return WT_ERR_BAD_MAGIC;

	wt_zero(wt, (uint32_t)sizeof(*wt));
	wt->timer_hz = timer_hz != 0u ? timer_hz : 1u;

	if (roi == 0) {
		wall_tracker_defaults(&defaults);
		roi = &defaults;
	}

	rc = wall_tracker_configure(wt, roi);
	if (rc != WT_OK)
		return rc;

	return WT_OK;
}

/* ------------------------------------------------------------------------- */
/* Profile construction                                                      */
/* ------------------------------------------------------------------------- */
/*
 * Depth profile: per-column RMS envelope over one carrier period, then the
 * lateral mean.
 *
 * Why RMS and not |acc|: the compounded frame is RF, so rectifying it leaves a
 * ripple at twice the carrier frequency. At 7.8 MHz and 39.06 um per sample
 * the carrier is 5.05 samples, i.e. the rectified ripple is 2.5 samples - the
 * same order as the wall-motion step we are trying to measure. The phase of
 * that ripple moves with the wall, so a rectified profile can move *backwards*
 * when the wall moves forwards (the host test caught exactly that).
 * Summing the square over exactly five samples averages cos^2 over one full
 * period (sum = 5/2), so the envelope is phase independent to the extent the
 * carrier sits at the probe centre frequency.
 *
 * Cost: (rows + 4) reads and (rows + 4) squares per column, one isqrt per
 * output sample per column.
 */
static void wt_profile_build(wall_tracker_t *wt, const volatile int32_t *acc,
			     uint32_t stride)
{
	const wall_roi_t *r = &wt->roi;
	uint32_t cols = (uint32_t)(r->x1 - r->x0) / r->xstep + 1u;
	uint32_t rows = (uint32_t)(r->z1 - r->z0) + 1u;
	uint32_t zi;
	uint32_t xi;

	for (zi = 0u; zi < rows; zi++)
		wt->profile[zi] = 0u;

	for (xi = 0u; xi < cols; xi++) {
		uint32_t x = (uint32_t)r->x0 + xi * r->xstep;
		uint64_t ring[5] = { 0u, 0u, 0u, 0u, 0u };
		uint64_t sum5 = 0u;

		for (zi = 0u; zi < rows + 4u; zi++) {
			int z = (int)r->z0 - 2 + (int)zi;
			uint64_t sq = 0u;

			if (z >= 0 && z < (int)WT_FRAME_DEPTH)
				sq = wt_square(acc[(uint32_t)z * stride + x]);

			sum5 += sq;
			if (zi >= 5u)
				sum5 -= ring[zi % 5u];
			ring[zi % 5u] = sq;

			if (zi >= 4u) {
				uint32_t env = wt_isqrt((sum5 + 2u) / 5u);

				wt->profile[zi - 4u] += env;
			}
		}
	}

	for (zi = 0u; zi < rows; zi++)
		wt->profile[zi] = (wt->profile[zi] + cols / 2u) / cols;
}

static void wt_profile_smooth(const uint32_t *src, uint32_t *dst, uint32_t n,
			      uint32_t taps)
{
	uint32_t half = taps / 2u;
	uint32_t i;

	for (i = 0u; i < n; i++) {
		uint32_t lo = i >= half ? i - half : 0u;
		uint32_t hi = (i + half < n) ? i + half : n - 1u;
		uint64_t sum = 0u;
		uint32_t j;

		for (j = lo; j <= hi; j++)
			sum += src[j];
		dst[i] = (uint32_t)((sum + (hi - lo + 1u) / 2u) /
				    (hi - lo + 1u));
	}
}

static uint32_t wt_profile_mean(const uint32_t *p, uint32_t n)
{
	uint64_t sum = 0u;
	uint32_t i;

	for (i = 0u; i < n; i++)
		sum += p[i];
	return (uint32_t)((sum + n / 2u) / n);
}

static void wt_peak_find(const uint32_t *p, uint32_t lo, uint32_t hi,
			 uint32_t *idx, uint32_t *val)
{
	uint32_t best = lo;
	uint32_t best_v = p[lo];
	uint32_t i;

	/* Strictly greater: ties resolve to the shallower sample, which is the
	 * near-wall convention and makes the result independent of loop order. */
	for (i = lo + 1u; i <= hi; i++) {
		if (p[i] > best_v) {
			best_v = p[i];
			best = i;
		}
	}
	*idx = best;
	*val = best_v;
}

/*
 * Half-maximum centroid around `peak_idx`, returned in Q8 samples relative to
 * the ROI start. The search is bounded to +/-8 samples and to the search
 * window, so a second wall inside the same window cannot drag the centroid.
 */
static uint32_t wt_peak_refine_q8(const uint32_t *p, uint32_t lo, uint32_t hi,
				  uint32_t peak_idx, uint32_t peak_val)
{
	uint32_t thr;
	uint32_t l;
	uint32_t r;
	uint32_t i;
	uint64_t sum_w = 0u;
	uint64_t sum_wp = 0u;
	uint32_t pos;
	uint32_t centre = peak_idx << 8;

	if (peak_val == 0u)
		return centre;

	thr = peak_val / 2u;
	l = peak_idx;
	r = peak_idx;
	while (l > lo && (peak_idx - l) < 8u && p[l - 1u] >= thr)
		l--;
	while (r < hi && (r - peak_idx) < 8u && p[r + 1u] >= thr)
		r++;

	for (i = l; i <= r; i++) {
		uint32_t w = p[i] > thr ? p[i] - thr : 0u;

		sum_w += w;
		sum_wp += (uint64_t)w * (uint64_t)(i << 8);
	}

	if (sum_w == 0u)
		return centre;

	pos = (uint32_t)((sum_wp + sum_w / 2u) / sum_w);

	/* A centroid may wander on a very asymmetric envelope; keep it inside
	 * one sample of the integer peak. */
	if (centre >= 256u && pos + 256u < centre)
		pos = centre - 256u;
	if (pos > centre + 256u)
		pos = centre + 256u;
	return pos;
}

/*
 * Peak-to-floor ratio in Q8, which is what the ROI gate is expressed in:
 * 320 means "the peak is at least 1.25 x the profile mean". A ratio and a
 * normalised contrast are not the same scale; conflating them made the gate
 * unsatisfiable in the first version of this file.
 */
static uint32_t wt_ratio_q8(uint32_t peak, uint32_t floor)
{
	uint64_t r;

	if (peak == 0u)
		return 0u;
	if (floor == 0u)
		return 0xFFFFu;
	if (peak <= floor)
		return 256u;

	r = ((uint64_t)peak << 8) / floor;
	return r > 0xFFFFu ? 0xFFFFu : (uint32_t)r;
}

/* Display quality: how far the peak stands above the mean, 0..255. */
static uint32_t wt_quality_q8(uint32_t peak, uint32_t floor)
{
	uint32_t c;

	if (peak == 0u || peak <= floor)
		return 0u;

	c = (uint32_t)((((uint64_t)(peak - floor)) << 8) / peak);
	return c > 255u ? 255u : c;
}

/* ------------------------------------------------------------------------- */
/* Timing                                                                    */
/* ------------------------------------------------------------------------- */
static void wt_update_timing(wall_tracker_t *wt, uint32_t now_ticks,
			     wall_result_t *out)
{
	if (wt->have_last_ticks != 0u) {
		uint32_t dt = wt->last_ticks - now_ticks; /* down counter */

		if (dt != 0u) {
			uint64_t us = ((uint64_t)dt * 1000000u +
				       wt->timer_hz / 2u) /
				      wt->timer_hz;
			uint32_t interval = (uint32_t)us;

			out->interval_us_last = interval;

			if (wt->interval_us_ema == 0u) {
				/* First interval is the reference, not jitter. */
				wt->interval_us_ema = interval;
			} else {
				uint32_t delta = wt_abs_diff_u32(
					interval, wt->interval_us_ema);
				uint64_t ema;

				out->jitter_us_last = delta;
				ema = (3ull * wt->jitter_us_ema + delta + 2ull) /
				      4ull;
				wt->jitter_us_ema = (uint32_t)ema;
				if (delta > wt->jitter_us_max)
					wt->jitter_us_max = delta;

				/* 1/8 IIR: smooth enough to ignore one late
				 * frame, fast enough to follow a rate change. */
				wt->interval_us_ema = (uint32_t)(
					(7ull * wt->interval_us_ema + interval +
					 4ull) /
					8ull);
			}
		}
	}

	wt->last_ticks = now_ticks;
	wt->have_last_ticks = 1u;
}

/* ------------------------------------------------------------------------- */
/* Holdover                                                                  */
/* ------------------------------------------------------------------------- */
static void wt_hold(wall_tracker_t *wt, wall_result_t *out, uint32_t flags)
{
	out->flags |= flags;
	if (wt->have_last_geometry != 0u) {
		out->flags |= US_TRACK_FLAG_HOLDOVER;
		out->diameter_q6 = wt->last_diam_q6;
		out->ant_depth_q6 = wt->last_ant_depth_q6;
		out->post_depth_q6 = wt->last_post_depth_q6;
		out->ant_z = (uint16_t)wt->last_ant_z;
		out->post_z = (uint16_t)wt->last_post_z;
		out->span = (uint16_t)(wt->last_post_z - wt->last_ant_z);
	}
}

/* ------------------------------------------------------------------------- */
/* Main entry                                                                */
/* ------------------------------------------------------------------------- */
int wall_tracker_process(wall_tracker_t *wt, const volatile int32_t *acc,
			 uint32_t acc_stride, uint32_t frame_seq,
			 uint32_t now_ticks, wall_result_t *out)
{
	const wall_roi_t *r;
	uint32_t rows;
	uint32_t ant_idx;
	uint32_t post_idx;
	uint32_t ant_val;
	uint32_t post_val;
	uint32_t floor_val;
	uint32_t ant_q8;
	uint32_t post_q8;
	uint32_t ant_z_q8;
	uint32_t post_z_q8;
	uint32_t ant_z_int;
	uint32_t post_z_int;
	uint32_t span;
	uint32_t ant_ratio;
	uint32_t post_ratio;
	int32_t ant_depth;
	int32_t post_depth;
	int32_t diameter;
	int valid;

	if (wt == 0 || out == 0 || acc == 0 || acc_stride < WT_FRAME_STRIDE)
		return -1;

	wt_zero(out, (uint32_t)sizeof(*out));
	out->frame_seq = frame_seq;

	r = &wt->roi;
	if (wall_tracker_scan_cost(r) == 0u) {
		out->flags = US_TRACK_FLAG_ROI_INVALID;
		return 1;
	}

	/* A repeated FRAME_SEQ is not a frame: do not age the timing state or
	 * count it twice. */
	if (wt->have_last_seq != 0u && frame_seq == wt->last_seq) {
		wt_hold(wt, out, US_TRACK_FLAG_DUPLICATE);
		out->frames_tracked = wt->frames_tracked;
		out->frames_missed = wt->frames_missed;
		out->jitter_us_mean = wt->jitter_us_ema;
		out->jitter_us_max = wt->jitter_us_max;
		return 1;
	}

	if (wt->have_last_seq != 0u) {
		uint32_t delta = frame_seq - wt->last_seq;

		if (delta > 1u)
			wt->frames_missed += delta - 1u;
	}

	wt_update_timing(wt, now_ticks, out);
	wt->last_seq = frame_seq;
	wt->have_last_seq = 1u;
	wt->frames_tracked++;

	rows = (uint32_t)(r->z1 - r->z0) + 1u;

	wt_profile_build(wt, acc, acc_stride);
	wt_profile_smooth(wt->profile, wt->profile_smooth, rows, r->smooth);
	floor_val = wt_profile_mean(wt->profile_smooth, rows);

	wt_peak_find(wt->profile_smooth, (uint32_t)r->ant0 - r->z0,
		     (uint32_t)r->ant1 - r->z0, &ant_idx, &ant_val);
	wt_peak_find(wt->profile_smooth, (uint32_t)r->post0 - r->z0,
		     (uint32_t)r->post1 - r->z0, &post_idx, &post_val);

	out->ant_peak = ant_val;
	out->post_peak = post_val;
	out->noise_floor = floor_val;

	ant_ratio = wt_ratio_q8(ant_val, floor_val);
	post_ratio = wt_ratio_q8(post_val, floor_val);
	out->quality_q8 = wt_quality_q8(ant_val < post_val ? ant_val : post_val,
					floor_val);

	if (ant_ratio < r->min_contrast_q8 ||
	    post_ratio < r->min_contrast_q8) {
		wt_hold(wt, out, US_TRACK_FLAG_LOW_CONTRAST);
		out->frames_tracked = wt->frames_tracked;
		out->frames_missed = wt->frames_missed;
		out->jitter_us_mean = wt->jitter_us_ema;
		out->jitter_us_max = wt->jitter_us_max;
		return 1;
	}

	ant_q8 = wt_peak_refine_q8(wt->profile_smooth,
				  (uint32_t)r->ant0 - r->z0,
				  (uint32_t)r->ant1 - r->z0, ant_idx,
				  ant_val);
	post_q8 = wt_peak_refine_q8(wt->profile_smooth,
				   (uint32_t)r->post0 - r->z0,
				   (uint32_t)r->post1 - r->z0, post_idx,
				   post_val);

	ant_z_q8 = ((uint32_t)r->z0 << 8) + ant_q8;
	post_z_q8 = ((uint32_t)r->z0 << 8) + post_q8;

	/* Publish the refined position rounded to the nearest sample, not the
	 * raw profile maximum: envelope ripple can put the integer maximum one
	 * sample off while the centroid is correct. */
	ant_z_int = (ant_z_q8 + 128u) >> 8;
	post_z_int = (post_z_q8 + 128u) >> 8;
	span = post_z_int > ant_z_int ? post_z_int - ant_z_int : 0u;

	ant_depth = wt_depth_q6(ant_z_q8);
	post_depth = wt_depth_q6(post_z_q8);
	diameter = post_depth - ant_depth;

	valid = 1;
	if (post_z_int <= ant_z_int)
		valid = 0;
	if (span < r->min_span || span > r->max_span)
		valid = 0;
	if (diameter <= 0)
		valid = 0;

	if (valid == 0) {
		wt_hold(wt, out, 0u);
		out->quality_q8 = wt_quality_q8(
			ant_val < post_val ? ant_val : post_val, floor_val);
		out->ant_peak = ant_val;
		out->post_peak = post_val;
		out->noise_floor = floor_val;
		out->frames_tracked = wt->frames_tracked;
		out->frames_missed = wt->frames_missed;
		out->jitter_us_mean = wt->jitter_us_ema;
		out->jitter_us_max = wt->jitter_us_max;
		return 1;
	}

	out->flags |= US_TRACK_FLAG_ANT_FOUND | US_TRACK_FLAG_POST_FOUND;
	out->ant_z = (uint16_t)ant_z_int;
	out->post_z = (uint16_t)post_z_int;
	out->span = (uint16_t)span;
	out->ant_depth_q6 = ant_depth;
	out->post_depth_q6 = post_depth;
	out->diameter_q6 = diameter;

	if (wt->have_last_geometry != 0u) {
		uint32_t dt = wt->last_geometry_ticks - now_ticks;

		if (dt != 0u) {
			int64_t wall_num = (int64_t)(ant_depth -
						     wt->last_ant_depth_q6) *
					   (int64_t)wt->timer_hz;
			int64_t lumen_num =
				(int64_t)(diameter - wt->last_diam_q6) *
				(int64_t)wt->timer_hz;

			wt->wall_vel_q6 = wt_clamp_i64(wall_num / (int64_t)dt);
			wt->lumen_vel_q6 = wt_clamp_i64(lumen_num / (int64_t)dt);
			out->wall_vel_q6 = wt->wall_vel_q6;
			out->lumen_vel_q6 = wt->lumen_vel_q6;
			out->flags |= US_TRACK_FLAG_MOTION_VALID;
		}
	}

	wt->last_ant_depth_q6 = ant_depth;
	wt->last_post_depth_q6 = post_depth;
	wt->last_diam_q6 = diameter;
	wt->last_ant_z = out->ant_z;
	wt->last_post_z = out->post_z;
	wt->last_geometry_ticks = now_ticks;
	wt->have_last_geometry = 1u;

	out->frames_tracked = wt->frames_tracked;
	out->frames_missed = wt->frames_missed;
	out->jitter_us_mean = wt->jitter_us_ema;
	out->jitter_us_max = wt->jitter_us_max;
	return 0;
}
