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
 * Integer square root, exact, by binary search over the 22-bit result range.
 *
 * Inputs here are sums of five clamped squares divided by five, so
 * n < 2^40 and the root is < 2^20; 22 halvings cover it. The original version
 * walked all 32 digits of a 64-bit value (with 64-bit shifts on a 32-bit core)
 * and was the single largest term in the per-sample cost: at 4,688 samples per
 * frame it was milliseconds, and it scaled with whatever ROI the mailbox
 * handed us. This form is ~215 instructions per sample including everything
 * else in the profile loop, and the host test compares it against the
 * digit-by-digit reference for every boundary and a random sweep.
 */
static uint32_t wt_isqrt(uint64_t n)
{
	uint64_t lo = 0u;
	uint64_t hi = 1ull << 22;	/* strictly greater than sqrt(n) */

	while (lo + 1u < hi) {
		uint64_t mid = (lo + hi) >> 1;

		if (mid * mid <= n)
			lo = mid;
		else
			hi = mid;
	}
	return (uint32_t)lo;
}

/*
 * floor((v + 2) / 5) for v < 2^43, without a 64-bit divide.
 *
 * v is the five-row sum of clamped squares: v <= 5 * 2^40 < 2^43. GCC turns a
 * `/ 5u` on a uint64_t into __aeabi_uldivmod, a software 64-bit divide per
 * sample per column, which at 5,520 samples is milliseconds.
 *
 * Granlund-Montgomery: with M = ceil(2^66 / 5) = 0xCCCCCCCCCCCCCCCD the error
 * term M*5 - 2^66 is 1, so floor(v*M / 2^66) == floor(v/5) for every v < 2^66.
 * Only the high half of the 64x64 product is needed; `unsigned __int128` does
 * not exist on 32-bit ARM, so the 32-bit partial products are summed by hand
 * (four UMULL/UMLAL, ~10 instructions).
 */
static uint64_t wt_mulhi64(uint64_t a, uint64_t b)
{
	uint64_t a_lo = (uint32_t)a;
	uint64_t a_hi = a >> 32;
	uint64_t b_lo = (uint32_t)b;
	uint64_t b_hi = b >> 32;
	uint64_t lo_lo = a_lo * b_lo;
	uint64_t hi_lo = a_hi * b_lo;
	uint64_t lo_hi = a_lo * b_hi;
	uint64_t hi_hi = a_hi * b_hi;
	uint64_t mid = (lo_lo >> 32) + (uint32_t)hi_lo + (uint32_t)lo_hi;

	return hi_hi + (hi_lo >> 32) + (lo_hi >> 32) + (mid >> 32);
}

static uint32_t wt_div5_round(uint64_t v)
{
	return (uint32_t)(wt_mulhi64(v + 2u, 0xCCCCCCCCCCCCCCCDull) >> 2);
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

/* Number of selected columns; callers have already rejected xstep == 0. */
static uint32_t wt_cols(const wall_roi_t *r)
{
	return (uint32_t)(r->x1 - r->x0) / r->xstep + 1u;
}

/*
 * One 32-byte aligned line read. On ARM this is a single LDM, which the A9
 * issues as one burst on AXI; eight separate 32-bit loads to the same
 * non-cacheable line each pay a full round trip. On the host it is the same
 * eight loads, so the host test exercises the identical column arithmetic.
 */
void wall_tracker_read_line(void *dst, const volatile int32_t *src)
{
#ifdef __arm__
	register const volatile int32_t *s asm("r0") = src;
	register int32_t *d asm("r1") = (int32_t *)dst;

	__asm volatile("ldmia r0, {r2-r9}\n\t"
		       "stmia r1, {r2-r9}"
		       :
		       : "r"(s), "r"(d)
		       : "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9",
			 "memory");
#else
	int32_t *d = (int32_t *)dst;
	uint32_t i;

	for (i = 0u; i < 8u; i++)
		d[i] = src[i];
#endif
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

void wall_tracker_carotid_defaults(wall_roi_t *roi)
{
	/* Measured on the real acquisition, not guessed. `7_long_bifur_R_0000`
	 * at frames 0..29 (N_pw 1/3/5, fabric 256 x 768 grid) has an anechoic
	 * lumen from ~11.2 to ~13.3 mm bounded by an anterior wall at
	 * ~10.3-11.0 mm and a much brighter posterior wall at ~14.3-14.4 mm.
	 * The previous defaults (17.5..29.2 mm) started *below* the anatomy, in
	 * the noise floor, which is why silicon reported LOW_CONTRAST with
	 * diameter 0 (journal 2026-11-26).
	 *
	 * These values are the `--align-t0` (default since 2026-11-26) geometry:
	 * removing the dataset's leading-edge constant moves the posterior wall
	 * from 13.9 to 14.4 mm, so the old post window (190..235 = 12.4..14.2 mm)
	 * clipped the peak at its last row. z = (mm - 5) / 0.0390625: z0 = 135 ->
	 * 10.3 mm, z1 = 295 -> 16.5 mm. The 40-sample (1.6 mm) span gate rejects
	 * a merged wall pair; 160 samples is the ROI depth and is the largest
	 * span the validator accepts. x 120..151 is -1.1..+3.5 mm: the strip the
	 * wall pair stays clean in across all 30 cardiac frames and all modes.
	 *
	 * Fabric-race budget: the 165 rows actually read (z0 - 2 .. z1 + 2) at
	 * the measured read cost are ~2.57 ms, inside WT_GUARD_US(133) = 2.86 ms.
	 */
	roi->x0 = 120u;
	roi->x1 = 151u;
	roi->z0 = 135u;
	roi->z1 = 295u;
	roi->ant0 = 135u;
	roi->ant1 = 178u;
	roi->post0 = 195u;
	roi->post1 = 255u;
	roi->min_span = 40u;	/* 1.6 mm                                   */
	roi->max_span = 160u;	/* 6.25 mm, = z1 - z0                       */
	roi->min_contrast_q8 = 320u;
	roi->xstep = 2u;
	roi->smooth = 7u;
	roi->reserved = 0u;
}

/*
 * Shape + size validation, shared by configure() and fits(). Returns WT_OK or
 * the first WT_ERR_*, and reports the word count and the number of distinct
 * 32-byte lines the strip spans.
 */
static int wt_validate_roi(const wall_roi_t *roi, uint32_t *cost_out,
			   uint32_t *nload_out)
{
	uint32_t cost;
	uint32_t cols;
	uint32_t xl;
	uint32_t xi;
	uint32_t n = 0u;
	uint32_t last_line = 0xFFFFFFFFu;

	if (roi == 0)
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

	/* Column map limits: the window and the line reader are fixed-size. */
	cols = wt_cols(roi);
	if (cols == 0u || cols > WT_MAX_COLS)
		return WT_ERR_TOO_LARGE;

	xl = (uint32_t)roi->x0 & ~7u;
	for (xi = 0u; xi < cols; xi++) {
		uint32_t line = ((uint32_t)roi->x0 + xi * roi->xstep - xl) >> 3;

		if (line != last_line) {
			n++;
			last_line = line;
		}
	}
	if (n == 0u || n > WT_MAX_LINES)
		return WT_ERR_TOO_LARGE;

	if (cost_out != 0)
		*cost_out = cost;
	if (nload_out != 0)
		*nload_out = n;
	return WT_OK;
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

uint32_t wall_tracker_scan_loads(const wall_tracker_t *wt,
				 const wall_roi_t *roi)
{
	uint32_t rows;
	uint32_t cost;
	uint32_t nload;

	if (wt == 0 || roi == 0)
		return 0u;
	if (wt_validate_roi(roi, &cost, &nload) != WT_OK)
		return 0u;

	rows = (uint32_t)(roi->z1 - roi->z0) + 1u + 4u;
	if (wt->use_lines == 0u)
		return cost;		/* one load per word */
	return nload * rows;
}

/* Pick the read mode for the configured ROI from the measured costs. */
static void wt_choose_mode(wall_tracker_t *wt)
{
	uint32_t rows;
	uint64_t line_ns;
	uint64_t word_ns;

	wt->use_lines = 0u;
	if (wt->lines_ok == 0u || wt->ns_word == 0u || wt->ns_line == 0u)
		return;

	rows = (uint32_t)(wt->roi.z1 - wt->roi.z0) + 1u + 4u;
	line_ns = (uint64_t)wt->nload * rows * wt->ns_line;
	word_ns = (uint64_t)wt->cols * rows * wt->ns_word;
	if (line_ns < word_ns)
		wt->use_lines = 1u;
}

/* Fill the column -> (line, word) map and the compact list of used lines. */
static void wt_build_map(wall_tracker_t *wt)
{
	const wall_roi_t *r = &wt->roi;
	uint32_t xl = (uint32_t)r->x0 & ~7u;
	uint32_t cols = wt_cols(r);
	uint32_t n = 0u;
	uint32_t xi;

	for (xi = 0u; xi < cols; xi++) {
		uint32_t off = (uint32_t)r->x0 + xi * r->xstep - xl;

		wt->col_word[xi] = (uint8_t)(off & 7u);
		if (xi == 0u || (off >> 3) != (wt->load_off[n - 1u] >> 3)) {
			wt->load_off[n] = (uint16_t)((off >> 3) << 3);
			wt->load_xi0[n] = (uint8_t)xi;
			wt->load_xi1[n] = (uint8_t)(xi + 1u);
			n++;
		} else {
			wt->load_xi1[n - 1u] = (uint8_t)(xi + 1u);
		}
	}
	wt->cols = (uint8_t)cols;
	wt->nload = (uint8_t)n;
}

int wall_tracker_configure(wall_tracker_t *wt, const wall_roi_t *roi)
{
	int rc;

	if (wt == 0 || roi == 0)
		return WT_ERR_BAD_MAGIC;

	rc = wt_validate_roi(roi, 0, 0);
	if (rc != WT_OK)
		return rc;

	wt->roi = *roi;
	wt_build_map(wt);
	wt_choose_mode(wt);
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
 * Order: row-major, so one 32-byte line load serves up to eight selected
 * columns. The 5-sample depth window is carried forward as a per-column sum of
 * squares (`col_sq`) with the leaving row subtracted, so each sample costs one
 * square, one subtraction and one isqrt.
 *
 * Cost: (rows + 4) line loads and (rows + 4) x cols squares per frame, one
 * isqrt per output sample per column.
 */
static void wt_acc_sample(wall_tracker_t *wt, uint32_t xi, uint32_t slot,
			  int32_t v, uint32_t zi)
{
	int32_t old = wt->ring[slot][xi];

	wt->col_sq[xi] += wt_square(v) - wt_square(old);
	wt->ring[slot][xi] = v;
	if (zi >= 4u)
		wt->profile[zi - 4u] += wt_isqrt(wt_div5_round(wt->col_sq[xi]));
}

static void wt_profile_build(wall_tracker_t *wt, const volatile int32_t *acc,
			     uint32_t stride)
{
	const wall_roi_t *r = &wt->roi;
	uint32_t cols = wt_cols(r);
	uint32_t rows = (uint32_t)(r->z1 - r->z0) + 1u;
	uint32_t xl = (uint32_t)r->x0 & ~7u;
	uint32_t zi;
	uint32_t xi;
	uint32_t li;

	for (zi = 0u; zi < rows; zi++)
		wt->profile[zi] = 0u;

	/* wt_zero, not a plain loop: GCC with -mfpu=neon turns a short clear
	 * loop over these arrays into vmov/vstr, and the Makefile rejects any
	 * VFP/NEON instruction in this object. */
	wt_zero(wt->col_sq, (uint32_t)sizeof(wt->col_sq));
	wt_zero(wt->ring, (uint32_t)sizeof(wt->ring));

	for (zi = 0u; zi < rows + 4u; zi++) {
		int z = (int)r->z0 - 2 + (int)zi;
		uint32_t slot = zi % 5u;

		if (z >= 0 && z < (int)WT_FRAME_DEPTH) {
			const volatile int32_t *rp =
				acc + (uint32_t)z * stride;

			if (wt->use_lines != 0u) {
				int32_t line[8];

				for (li = 0u; li < wt->nload; li++) {
					wall_tracker_read_line(
						line,
						rp + xl + wt->load_off[li]);
					for (xi = wt->load_xi0[li];
					     xi < wt->load_xi1[li]; xi++)
						wt_acc_sample(wt, xi, slot,
							      line[wt->col_word[xi]],
							      zi);
				}
			} else {
				for (xi = 0u; xi < cols; xi++)
					wt_acc_sample(wt, xi, slot,
						      rp[(uint32_t)r->x0 +
							 xi * r->xstep],
						      zi);
			}
		} else {
			/* Outside the frame: the window sees zeros, exactly
			 * as the per-sample version did. */
			for (xi = 0u; xi < cols; xi++)
				wt_acc_sample(wt, xi, slot, 0, zi);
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

/* Display quality: how far the peak stands above the reference, 0..255. */
static uint32_t wt_quality_q8(uint32_t peak, uint32_t floor)
{
	uint32_t c;

	if (peak == 0u || peak <= floor)
		return 0u;

	c = (uint32_t)((((uint64_t)(peak - floor)) << 8) / peak);
	return c > 255u ? 255u : c;
}

/*
 * Mean of the smoothed profile over an inclusive relative-index range, with a
 * fallback when the range is empty. Used for the lumen floor.
 */
static uint32_t wt_range_mean(const uint32_t *p, uint32_t lo, uint32_t hi,
			      uint32_t fallback)
{
	uint64_t sum = 0u;
	uint32_t i;

	if (lo > hi)
		return fallback;
	for (i = lo; i <= hi; i++)
		sum += p[i];
	return (uint32_t)((sum + (hi - lo + 1u) / 2u) / (hi - lo + 1u));
}

/* ------------------------------------------------------------------------- */
/* Timing                                                                    */
/* ------------------------------------------------------------------------- */
/* 64-bit ticks -> microseconds, saturating at 2^32-1 (a stall, not a wrap). */
static uint32_t wt_ticks_to_us(uint32_t hz, uint64_t ticks)
{
	uint64_t whole;
	uint64_t rem;
	uint64_t us;

	if (hz == 0u)
		return 0u;
	whole = ticks / hz;
	rem = ticks - whole * hz;
	us = whole * 1000000u + (rem * 1000000u + hz / 2u) / hz;
	return us > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)us;
}

static void wt_update_timing(wall_tracker_t *wt, uint64_t now_ticks,
			     wall_result_t *out)
{
	if (wt->have_last_ticks != 0u) {
		/* The global timer counts up, so the delta is now - last. The
		 * old private-timer form was last - now and aliased every
		 * 1 ms (see core1_tick.h). */
		uint64_t dt = now_ticks - wt->last_ticks;

		if (dt != 0u) {
			uint32_t interval = wt_ticks_to_us(wt->timer_hz, dt);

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
			 uint64_t now_ticks, wall_result_t *out)
{
	const wall_roi_t *r;
	uint32_t rows;
	uint32_t ant_idx;
	uint32_t post_idx;
	uint32_t ant_val;
	uint32_t post_val;
	uint32_t floor_val;
	uint32_t floor_lumen;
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
	 * count it twice. FRAME_SEQ is the fabric's 16-bit completed-frame
	 * count (ADR-0003 §6: `seq_cnt` is `unsigned(15 downto 0)`, wrapping
	 * every 65,536 frames), so every comparison and delta is masked to 16
	 * bits. Without the mask one wrap adds 2^32 - 65,535 to frames_missed:
	 * the live board reported 0xFFFF0000 after ~17 min of uptime
	 * (journal 2026-11-26). */
	if (wt->have_last_seq != 0u &&
	    (uint16_t)frame_seq == (uint16_t)wt->last_seq) {
		wt_hold(wt, out, US_TRACK_FLAG_DUPLICATE);
		out->frames_tracked = wt->frames_tracked;
		out->frames_missed = wt->frames_missed;
		out->jitter_us_mean = wt->jitter_us_ema;
		out->jitter_us_max = wt->jitter_us_max;
		return 1;
	}

	if (wt->have_last_seq != 0u) {
		uint32_t delta = (uint32_t)(uint16_t)(
			(uint16_t)frame_seq - (uint16_t)wt->last_seq);

		if (delta > 1u)
			wt->frames_missed += delta - 1u;
	}

	wt_update_timing(wt, now_ticks, out);
	wt->last_seq = (uint16_t)frame_seq;
	wt->have_last_seq = 1u;
	wt->frames_tracked++;

	rows = (uint32_t)(r->z1 - r->z0) + 1u;

	wt_profile_build(wt, acc, acc_stride);
	wt_profile_smooth(wt->profile, wt->profile_smooth, rows, r->smooth);
	floor_val = wt_profile_mean(wt->profile_smooth, rows);

	/*
	 * Wall contrast is measured against the *lumen*, not against the ROI
	 * mean. On a real carotid the posterior wall is 10-20 dB brighter than
	 * the anterior one, so the ROI mean sits above the anterior wall and
	 * peak/mean < 1 on every frame: LOW_CONTRAST with a perfectly visible
	 * lumen (journal 2026-11-26). The physically meaningful floor is the
	 * darkest part of the profile *between* the two search windows, which
	 * is the lumen; validation guarantees ant1 < post0, so the gap is
	 * either non-empty or one sample wide. A flat, silent or saturated
	 * frame has floor == peak and still fails the gate (ratio 1.0x), which
	 * is exactly what the low-contrast regression checks.
	 */
	floor_lumen = wt_range_mean(wt->profile_smooth,
				    (uint32_t)(r->ant1 - r->z0) + 1u,
				    (uint32_t)(r->post0 - r->z0) - 1u,
				    floor_val);

	wt_peak_find(wt->profile_smooth, (uint32_t)r->ant0 - r->z0,
		     (uint32_t)r->ant1 - r->z0, &ant_idx, &ant_val);
	wt_peak_find(wt->profile_smooth, (uint32_t)r->post0 - r->z0,
		     (uint32_t)r->post1 - r->z0, &post_idx, &post_val);

	out->ant_peak = ant_val;
	out->post_peak = post_val;
	out->noise_floor = floor_val;

	ant_ratio = wt_ratio_q8(ant_val, floor_lumen);
	post_ratio = wt_ratio_q8(post_val, floor_lumen);
	out->quality_q8 = wt_quality_q8(ant_val < post_val ? ant_val : post_val,
					floor_lumen);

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
			ant_val < post_val ? ant_val : post_val, floor_lumen);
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
		uint64_t dt64 = now_ticks - wt->last_geometry_ticks;

		if (dt64 != 0u) {
			int64_t dt = (int64_t)dt64;
			int64_t wall_num = (int64_t)(ant_depth -
						     wt->last_ant_depth_q6) *
					   (int64_t)wt->timer_hz;
			int64_t lumen_num =
				(int64_t)(diameter - wt->last_diam_q6) *
				(int64_t)wt->timer_hz;

			wt->wall_vel_q6 = wt_clamp_i64(wall_num / dt);
			wt->lumen_vel_q6 = wt_clamp_i64(lumen_num / dt);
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

/* ------------------------------------------------------------------------- */
/* Read-cost model and the fabric race budget                                */
/* ------------------------------------------------------------------------- */
void wall_tracker_set_read_cost(wall_tracker_t *wt, uint32_t ns_word,
				uint32_t ns_line, int use_lines)
{
	if (wt == 0)
		return;

	wt->ns_word = ns_word;
	wt->ns_line = ns_line;
	wt->lines_ok = use_lines != 0 ? 1u : 0u;
	wt_choose_mode(wt);
}

uint32_t wall_tracker_estimate_us(const wall_tracker_t *wt,
				  const wall_roi_t *roi)
{
	uint32_t cost;
	uint32_t nload;
	uint32_t loads;
	uint32_t words;
	uint64_t ns;

	if (wt == 0 || wt_validate_roi(roi, &cost, &nload) != WT_OK)
		return 0xFFFFFFFFu;

	words = cost;
	if (wt->use_lines != 0u) {
		loads = nload * ((uint32_t)(roi->z1 - roi->z0) + 1u + 4u);
		ns = (uint64_t)loads * wt->ns_line;
	} else {
		ns = (uint64_t)words * wt->ns_word;
	}
	ns += (uint64_t)words * WT_NS_PER_SAMPLE;
	return (uint32_t)(ns / 1000u);
}

int wall_tracker_fits(const wall_tracker_t *wt, const wall_roi_t *roi)
{
	uint32_t estimate;
	uint32_t rows;
	uint32_t per_row_ns;
	uint32_t first_row;

	if (wt == 0 || roi == 0)
		return 0;
	if (wt_validate_roi(roi, 0, 0) != WT_OK)
		return 0;
	/* Without a measurement the estimate is meaningless: refuse rather
	 * than gamble on the one ROI that stalls the tracker. */
	if (wt->ns_word == 0u && wt->ns_line == 0u)
		return 0;

	estimate = wall_tracker_estimate_us(wt, roi);
	rows = (uint32_t)(roi->z1 - roi->z0) + 1u + 4u;
	per_row_ns = (uint32_t)(((uint64_t)estimate * 1000u) / rows);

	/* Must sweep faster than the fabric writes: 80 % of one row time. */
	if ((uint64_t)per_row_ns * 5u > (uint64_t)WT_GUARD_ROW_US * 1000u * 4u)
		return 0;

	/* Must start before the fabric reaches the first row it reads.
	 * wt_profile_build runs from z0 - 2 over rows + 4 samples, so the
	 * wake-up plus the four-row apron has to complete before the fabric
	 * rewrites row z0 - 2 - which happens 2 x WT_GUARD_ROW_US (40 us)
	 * earlier than for z0. Checking z0 instead left exactly that hole.
	 * Clamp at row 0 for z0 < 2; the wake-up alone already exceeds
	 * WT_GUARD_US(0) = 200 us, so those ROIs are refused below. */
	first_row = roi->z0 >= 2u ? (uint32_t)roi->z0 - 2u : 0u;
	if (WT_WAKE_US + (uint32_t)((per_row_ns * 4u) / 1000u) >
	    WT_GUARD_US(first_row))
		return 0;

	return 1;
}
