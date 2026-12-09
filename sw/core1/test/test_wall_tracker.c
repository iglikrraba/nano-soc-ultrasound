/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * test_wall_tracker.c - host unit test for wall_tracker.c.
 *
 * The tracker is a measurement, so the test has to know the right answer
 * before it runs. It synthesises int32 Q28.4 accumulator frames with a known
 * anterior wall, a known posterior wall and a known lumen diameter, then moves
 * them through a 32-frame cardiac cycle (systolic distension, diastolic
 * recoil), adds deterministic speckle, and checks the tracker's diameter,
 * depth, motion direction, jitter and drop counters frame by frame.
 *
 * The synthesis is integer too: a triangular wall envelope times a 5-sample
 * rectified carrier plus an LCG noise field. Nothing here needs a board, an
 * FPU, or a dataset.
 *
 * Build and run with `make -C sw/core1/test`.
 */
#include <stdio.h>
#include <string.h>

#include "core1_tick.h"
#include "wall_tracker.h"

#define NX WT_FRAME_STRIDE
#define NZ WT_FRAME_DEPTH

/* One full 256 x 768 accumulator frame: 768 KiB, .bss only. */
static int32_t frame[NX * NZ];

static int failures;
static int checks;

#define CHECK(cond)                                                          \
	do {                                                                 \
		checks++;                                                    \
		if (!(cond)) {                                               \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++;                                          \
		}                                                            \
	} while (0)

#define CHECK_EQ(a, b)                                                       \
	do {                                                                 \
		long long _a = (long long)(a);                               \
		long long _b = (long long)(b);                               \
		checks++;                                                    \
		if (_a != _b) {                                              \
			printf("FAIL %s:%d: %s == %s (%lld vs %lld)\n",       \
			       __FILE__, __LINE__, #a, #b, _a, _b);          \
			failures++;                                          \
		}                                                            \
	} while (0)

#define CHECK_NEAR(a, b, tol)                                                \
	do {                                                                 \
		long long _a = (long long)(a);                               \
		long long _b = (long long)(b);                               \
		long long _t = (long long)(tol);                             \
		checks++;                                                    \
		if (_a - _b > _t || _b - _a > _t) {                          \
			printf("FAIL %s:%d: %s=%lld not within %s=%lld +/- %lld\n", \
			       __FILE__, __LINE__, #a, _a, #b, _b, _t);      \
			failures++;                                          \
		}                                                            \
	} while (0)

/* ------------------------------------------------------------------------- */
/* Deterministic frame synthesis                                             */
/* ------------------------------------------------------------------------- */
static uint32_t lcg_state;

static uint32_t lcg_next(void)
{
	lcg_state = lcg_state * 1664525u + 1013904223u;
	return lcg_state;
}

/* cos(2*pi*k/5) * 127: the RF carrier is ~5 samples per wavelength at
 * 7.8 MHz and 39.06 um per sample. Rectifying it leaves a 2.5-sample ripple
 * that the 7-tap depth filter is supposed to remove. */
static const int8_t carrier5[5] = { 127, 39, -103, -103, 39 };

/* 0 .. 4096 triangular wall envelope, zero outside +/- halfwidth. */
static uint32_t envelope(int z, int centre, int halfwidth)
{
	int d = z - centre;

	if (d < 0)
		d = -d;
	if (d >= halfwidth)
		return 0u;
	return (uint32_t)(((halfwidth - d) * 4096) / halfwidth);
}

/*
 * Fill `frame` with two walls. `amp` is Q28.4; noise is +/- 4096 LSB, i.e.
 * about 21 dB below a 48,000-LSB wall before the lateral average.
 */
static void synth_frame(int ant_z, int post_z, uint32_t seed)
{
	const int halfwidth = 18;	/* 0.70 mm base width */
	const int32_t amp = 48000;
	uint32_t z;

	lcg_state = seed;

	for (z = 0u; z < NZ; z++) {
		uint32_t env = envelope((int)z, ant_z, halfwidth) +
			       envelope((int)z, post_z, halfwidth);
		int32_t carrier = carrier5[z % 5u];
		uint32_t x;

		for (x = 0u; x < NX; x++) {
			int32_t noise = (int32_t)(lcg_next() >> 19) - 4096;
			int32_t v = (int32_t)((env * (uint32_t)amp) / 4096u);

			v = (v * carrier) / 128;
			frame[z * NX + x] = v + noise;
		}
	}
}

/*
 * The measured carotid profile, as an integer amplitude envelope.
 *
 * This is the shape host/wall_tracker_check.py measured on the real
 * `7_long_bifur_R_0000` accumulator (median of 10 frames, N_pw 1, fabric
 * grid): superficial tissue above the vessel, a weak anterior wall at
 * ~10.9 mm (about -12 dB vs the far wall), an anechoic lumen, and a much
 * brighter posterior wall at ~13.8 mm. The old equal-amplitude synthesis
 * could not reproduce the failure the real frame caused: peak/ROI-mean < 1
 * for the anterior wall on every frame.
 *
 * Amplitudes are Q28.4 counts before the carrier; the tracker sees their
 * RMS-5 ratio, which is the same for every feature.
 */
static uint32_t carotid_envelope(int z, int ant_z, int post_z)
{
	int base;
	uint32_t env;

	if (z < ant_z - 5)
		base = 10000;		/* superficial tissue                 */
	else if (z < post_z + 8)
		base = 3000;		/* anechoic lumen                     */
	else
		base = 10000;		/* tissue beyond the far wall         */

	env = (uint32_t)base;
	env += (envelope(z, ant_z, 7) * 13000u) / 4096u;   /* 3000 -> 16000 */
	env += (envelope(z, post_z, 10) * 80000u) / 4096u; /* 3000 -> 83000 */
	return env;
}

static void carotid_frame(int ant_z, int post_z, uint32_t seed)
{
	uint32_t z;

	lcg_state = seed;
	for (z = 0u; z < NZ; z++) {
		uint32_t env = carotid_envelope((int)z, ant_z, post_z);
		int32_t carrier = carrier5[z % 5u];
		uint32_t x;

		for (x = 0u; x < NX; x++) {
			int32_t noise = (int32_t)(lcg_next() >> 21) - 1024;
			int32_t v = (int32_t)((env * (uint32_t)(carrier + 128)) /
					      256u);

			frame[z * NX + x] = v + noise;
		}
	}
}

static int32_t q6_depth(int z)
{
	/* 5 mm origin + z * 30 mm / 768, rounded the same way the tracker does. */
	return (int32_t)(5 * 64 + (z * 5 + 1) / 2);
}

static int32_t q6_diameter(int span)
{
	return (int32_t)((span * 5 + 1) / 2);
}

/* One cardiac cycle, in samples of diameter away from 160. Values are
 * deliberately integer so the expected velocity sign is unambiguous. */
static const int16_t cardiac[32] = {
	0, 12, 24, 35, 44, 50, 54, 56,
	56, 54, 50, 44, 35, 24, 12, 0,
	0, -12, -24, -35, -44, -50, -54, -56,
	-56, -54, -50, -44, -35, -24, -12, 0,
};

struct cycle_result {
	int32_t diam_q6[64];
	int32_t lumen_vel_q6[64];
	uint32_t flags[64];
	uint32_t jitter_last[64];
};

/* ------------------------------------------------------------------------- */
/* Tests                                                                     */
/* ------------------------------------------------------------------------- */
static void test_defaults_and_validation(void)
{
	wall_tracker_t wt;
	wall_roi_t roi;
	wall_roi_t bad;
	int rc;

	printf("== defaults and validation\n");

	wall_tracker_defaults(&roi);
	CHECK_EQ(wall_tracker_scan_cost(&roi), 16u * 293u);
	CHECK(wall_tracker_scan_cost(&roi) <= WT_MAX_READS);
	CHECK(WT_MAX_READS < (uint32_t)NX * NZ);

	rc = wall_tracker_init(&wt, &roi, 400000000u);
	CHECK_EQ(rc, WT_OK);
	CHECK_EQ(wt.roi.x0, roi.x0);
	CHECK_EQ(wt.timer_hz, 400000000u);

	/* x1 out of range */
	bad = roi;
	bad.x1 = NX;
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_ERR_BOUNDS);

	/* z1 out of range */
	bad = roi;
	bad.z1 = NZ;
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_ERR_BOUNDS);

	/* Even smoothing window */
	bad = roi;
	bad.smooth = 4;
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_ERR_SMOOTH);

	/* Windows overlap: one peak could satisfy both searches */
	bad = roi;
	bad.ant1 = bad.post0;
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_ERR_WINDOW);

	/* Window outside the ROI */
	bad = roi;
	bad.post1 = roi.z1 + 1;
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_ERR_WINDOW);

	/* min > max */
	bad = roi;
	bad.min_span = bad.max_span + 1;
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_ERR_SPAN);

	/* max_span beyond the ROI */
	bad = roi;
	bad.max_span = (uint16_t)(roi.z1 - roi.z0) + 1;
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_ERR_SPAN);

	/* The full frame is explicitly not a legal ROI. */
	bad = roi;
	bad.x0 = 0;
	bad.x1 = NX - 1;
	bad.z0 = 0;
	bad.z1 = NZ - 1;
	bad.ant0 = 0;
	bad.ant1 = 200;
	bad.post0 = 300;
	bad.post1 = NZ - 1;
	bad.xstep = 1;
	bad.max_span = NZ - 1;
	CHECK_EQ(wall_tracker_scan_cost(&bad), (uint32_t)NX * (NZ + 4u));
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_ERR_TOO_LARGE);

	/* A failed configure must leave the previous ROI intact. */
	bad = roi;
	bad.z0 = 90;
	CHECK_EQ(wall_tracker_configure(&wt, &bad), WT_OK);
	CHECK_EQ(wt.roi.z0, 90);
	{
		wall_roi_t invalid = bad;

		invalid.x1 = NX;
		CHECK_EQ(wall_tracker_configure(&wt, &invalid), WT_ERR_BOUNDS);
		CHECK_EQ(wt.roi.z0, 90);
		CHECK_EQ(wt.roi.x1, bad.x1);
	}

	/* The tracker object is a .bss strip, not a frame buffer. */
	CHECK(sizeof(wall_tracker_t) <= 8192u);
	CHECK(sizeof(wall_tracker_t) < sizeof(frame));
}

static void test_static_walls(void)
{
	wall_tracker_t wt;
	wall_result_t res;
	int rc;

	printf("== static walls\n");

	synth_frame(150, 310, 0x12345678u);
	rc = wall_tracker_init(&wt, NULL, 400000000u);
	CHECK_EQ(rc, WT_OK);
	rc = wall_tracker_process(&wt, frame, NX, 1u, 0x80000000u, &res);

	CHECK_EQ(rc, 0);
	CHECK((res.flags & US_TRACK_FLAG_ANT_FOUND) != 0u);
	CHECK((res.flags & US_TRACK_FLAG_POST_FOUND) != 0u);
	CHECK((res.flags & US_TRACK_FLAG_MOTION_VALID) == 0u);
	CHECK_EQ(res.ant_z, 150u);
	CHECK_EQ(res.post_z, 310u);
	CHECK_EQ(res.span, 160u);
	CHECK_NEAR(res.diameter_q6, q6_diameter(160), 4);
	CHECK_NEAR(res.ant_depth_q6, q6_depth(150), 4);
	CHECK_NEAR(res.post_depth_q6, q6_depth(310), 4);
	CHECK(res.quality_q8 > 200u);
	CHECK(res.ant_peak > res.noise_floor);
	CHECK(res.frames_tracked == 1u);
	CHECK(res.frames_missed == 0u);
	CHECK_EQ(res.jitter_us_last, 0u);
}

static void test_depth_linearity(void)
{
	wall_tracker_t wt;
	wall_result_t res;
	int ant;
	int post;

	printf("== depth linearity (1-sample steps are 2.5 Q10.6 LSB)\n");

	CHECK_EQ(wall_tracker_init(&wt, NULL, 400000000u), WT_OK);
	for (post = 300; post < 312; post++) {
		ant = 150;
		synth_frame(ant, post, 0xA0000000u + (uint32_t)post);
		if (wall_tracker_process(&wt, frame, NX, (uint32_t)post, 0u,
					 &res) != 0)
			continue;
		CHECK_EQ(res.span, (uint16_t)(post - ant));
		CHECK_NEAR(res.diameter_q6, q6_diameter(post - ant), 4);
	}
}

static void test_cardiac_cycle(void)
{
	static struct cycle_result got;
	wall_tracker_t wt;
	wall_result_t res;
	wall_roi_t roi;
	uint32_t ticks = 0x80000000u;
	uint32_t seq = 100u;
	uint32_t expect_missed = 0u;
	uint32_t jitter_pattern[4] = { 0u, 4000u, 2000u, 0u };
	int i;
	int rc;

	printf("== cardiac cycle: 64 frames, systolic/diastolic motion\n");

	/* The synthetic lumen sweeps 4.1..8.4 mm, so the posterior search has
	 * to start below the default 280-sample window (20 mm is 11 mm of
	 * lumen plus the anterior wall). */
	wall_tracker_defaults(&roi);
	roi.z0 = 96;
	roi.z1 = 400;
	roi.ant0 = 96;
	roi.ant1 = 239;
	roi.post0 = 240;
	roi.post1 = 400;
	roi.max_span = 280;
	CHECK_EQ(wall_tracker_init(&wt, &roi, 400000000u), WT_OK);
	memset(&got, 0, sizeof(got));

	for (i = 0; i < 64; i++) {
		int cycle = cardiac[i % 32];
		int diam = 160 + cycle;
		int ant = 150 - cycle / 8;
		int post = ant + diam;
		int expected_sign;

		/* 40 ms nominal frame interval; the global timer counts up.
		 * A 4000-count excursion is 10 us at 400 MHz. */
		if (i != 0) {
			ticks += 16000000u;
			ticks += jitter_pattern[(i - 1) % 4];
		}

		if (i == 20) {
			seq += 3u;	/* two frames never arrived */
			expect_missed += 2u;
		} else {
			seq += 1u;
		}

		synth_frame(ant, post, 0x5EED0000u + (uint32_t)i);
		rc = wall_tracker_process(&wt, frame, NX, seq, ticks, &res);
		CHECK_EQ(rc, 0);
		CHECK((res.flags & US_TRACK_FLAG_ANT_FOUND) != 0u);
		CHECK((res.flags & US_TRACK_FLAG_POST_FOUND) != 0u);

		got.diam_q6[i] = res.diameter_q6;
		got.lumen_vel_q6[i] = res.lumen_vel_q6;
		got.flags[i] = res.flags;
		got.jitter_last[i] = res.jitter_us_last;

		CHECK_NEAR(res.diameter_q6, q6_diameter(diam), 5);
		CHECK_EQ(res.frames_missed, expect_missed);

		if (i > 0 && i != 20) {
			CHECK((res.flags & US_TRACK_FLAG_MOTION_VALID) != 0u);
			expected_sign = cardiac[i % 32] - cardiac[(i - 1) % 32];
			if (expected_sign > 0)
				CHECK(res.lumen_vel_q6 > 0);
			else if (expected_sign < 0)
				CHECK(res.lumen_vel_q6 < 0);
			else
				/* Flat part of the cycle: the velocity floor is
				 * one Q10.6 LSB of diameter over one frame,
				 * 1 * 400e6 / 16e6 = 25 LSB/s. Allow a few
				 * quantisation steps, but not a reversal. */
				CHECK_NEAR(res.lumen_vel_q6, 0, 100);
		}
	}

	/* Jitter: the second interval is nominal, then 10 us late. */
	CHECK_EQ(got.jitter_last[1], 0u);
	CHECK_EQ(got.jitter_last[2], 10u);
	CHECK(got.jitter_last[3] <= 10u);
	CHECK(res.jitter_us_max >= 10u);
	CHECK(res.jitter_us_mean > 0u && res.jitter_us_mean <= 10u);
	CHECK_EQ(res.frames_tracked, 64u);
	CHECK_EQ(res.frames_missed, 2u);

	/* The wall oscillates: the diameter must actually change both ways. */
	{
		int32_t lo = got.diam_q6[0];
		int32_t hi = got.diam_q6[0];

		for (i = 1; i < 64; i++) {
			if (got.diam_q6[i] < lo)
				lo = got.diam_q6[i];
			if (got.diam_q6[i] > hi)
				hi = got.diam_q6[i];
		}
		CHECK(hi - lo > 30);	/* > 0.47 mm excursion */
	}

	/* Systole (cycle rising) must show a positive diameter rate; diastole
	 * (cycle falling) a negative one. Frame 30 -> 31 is the end of the
	 * falling half; frame 6 -> 7 is the rising half. */
	CHECK(got.lumen_vel_q6[7] > 0);
	CHECK(got.lumen_vel_q6[23] < 0);
}

static void test_low_contrast_holdover(void)
{
	wall_tracker_t wt;
	wall_result_t res;
	int rc;

	printf("== low contrast and holdover\n");

	synth_frame(150, 310, 0x11111111u);
	CHECK_EQ(wall_tracker_init(&wt, NULL, 400000000u), WT_OK);
	rc = wall_tracker_process(&wt, frame, NX, 1u, 0x80000000u, &res);
	CHECK_EQ(rc, 0);
	CHECK(res.diameter_q6 > 0);

	/* A flat, noiseless frame has no wall contrast at all. */
	memset(frame, 0, sizeof(frame));
	rc = wall_tracker_process(&wt, frame, NX, 2u, 0x7F000000u, &res);
	CHECK_EQ(rc, 1);
	CHECK((res.flags & US_TRACK_FLAG_LOW_CONTRAST) != 0u);
	CHECK((res.flags & US_TRACK_FLAG_HOLDOVER) != 0u);
	CHECK_EQ(res.diameter_q6, wt.last_diam_q6);
	CHECK_EQ(res.quality_q8, 0u);

	/* A constant nonzero frame is the same failure with nonzero peaks. */
	{
		uint32_t i;

		for (i = 0u; i < NX * NZ; i++)
			frame[i] = 10000;
	}
	rc = wall_tracker_process(&wt, frame, NX, 3u, 0x7E000000u, &res);
	CHECK_EQ(rc, 1);
	CHECK((res.flags & US_TRACK_FLAG_LOW_CONTRAST) != 0u);
	CHECK(res.quality_q8 < 64u);
}

/*
 * The regression that the live carotid needed: a weak anterior wall and a
 * bright posterior wall. The old contrast gate (peak over the whole-ROI mean)
 * rejects this frame on the first frame; the lumen-floor gate accepts it and
 * finds the walls at the right depth. Asserting `ant_peak < noise_floor` pins
 * *why* the gate changed, so a future "simplification" back to the ROI mean
 * fails here instead of on silicon.
 */
static void test_real_carotid_profile(void)
{
	wall_tracker_t wt;
	wall_roi_t roi;
	wall_result_t res;
	int rc;

	printf("== real carotid profile: weak anterior wall, bright far wall\n");

	wall_tracker_carotid_defaults(&roi);
	CHECK_EQ(roi.x0, 120u);
	CHECK_EQ(roi.z0, 135u);
	CHECK_EQ(roi.post1, 255u);
	CHECK_EQ(roi.ant0, 135u);
	CHECK_EQ(roi.post0, 195u);
	CHECK(roi.max_span <= (uint16_t)(roi.z1 - roi.z0));

	CHECK_EQ(wall_tracker_init(&wt, &roi, 400000000u), WT_OK);

	carotid_frame(152, 226, 0xCAB07D11u);
	rc = wall_tracker_process(&wt, frame, NX, 1u, 0x80000000u, &res);
	CHECK_EQ(rc, 0);
	CHECK((res.flags & US_TRACK_FLAG_ANT_FOUND) != 0u);
	CHECK((res.flags & US_TRACK_FLAG_POST_FOUND) != 0u);
	CHECK((res.flags & US_TRACK_FLAG_LOW_CONTRAST) == 0u);
	CHECK((res.flags & US_TRACK_FLAG_HOLDOVER) == 0u);
	CHECK_NEAR(res.ant_z, 152, 3);
	CHECK_NEAR(res.post_z, 226, 3);
	CHECK_NEAR(res.diameter_q6, q6_diameter(74), 12);
	CHECK_NEAR(res.ant_depth_q6, q6_depth(152), 8);
	CHECK_NEAR(res.post_depth_q6, q6_depth(226), 8);
	CHECK(res.quality_q8 > 64u);
	/* The anterior wall is dimmer than the *far* wall and, on this frame,
	 * not 1.25x the ROI mean either: the old peak/ROI-mean gate could not
	 * pass it at any threshold. The gate is now peak/lumen, which passes. */
	CHECK(res.ant_peak < res.post_peak);
	CHECK((uint64_t)res.ant_peak * 256u
	      < (uint64_t)res.noise_floor * 320u);
	CHECK(res.post_peak > res.noise_floor);

	/* Both walls one sample deeper next frame: positive motion, same lumen. */
	carotid_frame(153, 227, 0xCAB07D12u);
	rc = wall_tracker_process(
		&wt, frame, NX, 2u,
		0x80000000u + (uint64_t)400000000u * 17200u / 1000000u, &res);
	CHECK_EQ(rc, 0);
	CHECK((res.flags & US_TRACK_FLAG_MOTION_VALID) != 0u);
	CHECK(res.wall_vel_q6 > 0);
	CHECK_NEAR(res.diameter_q6, q6_diameter(74), 18);
	CHECK(res.frames_tracked == 2u);
	CHECK(res.frames_missed == 0u);
}

static void test_duplicate_and_gap(void)
{
	wall_tracker_t wt;
	wall_result_t res;
	int rc;

	printf("== duplicate sequence number and drops\n");

	synth_frame(150, 300, 0x22222222u);
	CHECK_EQ(wall_tracker_init(&wt, NULL, 400000000u), WT_OK);

	rc = wall_tracker_process(&wt, frame, NX, 10u, 0x80000000u, &res);
	CHECK_EQ(rc, 0);
	CHECK_EQ(res.frames_tracked, 1u);

	/* A repeated FRAME_SEQ one nominal interval later. */
	rc = wall_tracker_process(&wt, frame, NX, 10u, 0x81000000u, &res);
	CHECK_EQ(rc, 1);
	CHECK((res.flags & US_TRACK_FLAG_DUPLICATE) != 0u);
	CHECK((res.flags & US_TRACK_FLAG_HOLDOVER) != 0u);
	CHECK_EQ(res.frames_tracked, 1u);
	CHECK_EQ(res.frames_missed, 0u);

	/* Jump 10 -> 15: four frames were lost. */
	rc = wall_tracker_process(&wt, frame, NX, 15u, 0x81E00000u, &res);
	CHECK_EQ(rc, 0);
	CHECK_EQ(res.frames_tracked, 2u);
	CHECK_EQ(res.frames_missed, 4u);

	/* FRAME_SEQ is the fabric's 16-bit completed-frame count (ADR-0003 §6:
	 * `seq_cnt` is unsigned(15 downto 0)). A wrap 0xFFFE -> 0xFFFF -> 0 is
	 * two single steps, not a 4-billion-frame jump; the next frame 2 is one
	 * gap. The live board caught the 32-bit form as frames_missed =
	 * 0xFFFF0000 after ~17 min of uptime (journal 2026-11-26). */
	{
		wall_tracker_t wt2;

		CHECK_EQ(wall_tracker_init(&wt2, NULL, 400000000u), WT_OK);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 0xFFFEu,
					      0x80000000u, &res),
			 0);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 0xFFFFu,
					      0x81000000u, &res),
			 0);
		CHECK_EQ(res.frames_missed, 0u);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 0u, 0x82000000u,
					      &res),
			 0);
		CHECK_EQ(res.frames_missed, 0u);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 2u, 0x83000000u,
					      &res),
			 0);
		CHECK_EQ(res.frames_missed, 1u);
	}
}

static void test_saturation_and_zero(void)
{
	wall_tracker_t wt;
	wall_result_t res;
	int rc;

	printf("== saturation and degenerate input\n");

	CHECK_EQ(wall_tracker_init(&wt, NULL, 400000000u), WT_OK);

	/* INT32_MIN in every ROI sample must saturate, not overflow. */
	{
		uint32_t i;

		for (i = 0u; i < NX * NZ; i++)
			frame[i] = INT32_MIN;
	}
	rc = wall_tracker_process(&wt, frame, NX, 1u, 0x80000000u, &res);
	CHECK_EQ(rc, 1);
	CHECK((res.flags & US_TRACK_FLAG_LOW_CONTRAST) != 0u);
	CHECK(res.frames_tracked == 1u);
	CHECK(res.ant_peak <= 0x7FFFFFFFu);

	/* All zeros: no peak and no held geometry to fall back on. */
	memset(frame, 0, sizeof(frame));
	rc = wall_tracker_process(&wt, frame, NX, 2u, 0x7F000000u, &res);
	CHECK_EQ(rc, 1);
	CHECK_EQ(res.diameter_q6, 0);
	CHECK((res.flags & US_TRACK_FLAG_ANT_FOUND) == 0u);

	/* Null arguments are rejected, not dereferenced. */
	CHECK_EQ(wall_tracker_process(NULL, frame, NX, 3u, 0u, &res), -1);
	CHECK_EQ(wall_tracker_process(&wt, NULL, NX, 3u, 0u, &res), -1);
	CHECK_EQ(wall_tracker_process(&wt, frame, NX, 3u, 0u, NULL), -1);
}

static void test_roi_relocation(void)
{
	wall_tracker_t wt;
	wall_result_t res;
	wall_roi_t roi;

	printf("== ROI relocation and scan-cost accounting\n");

	synth_frame(160, 320, 0x33333333u);
	CHECK_EQ(wall_tracker_init(&wt, NULL, 400000000u), WT_OK);
	CHECK_EQ(wall_tracker_process(&wt, frame, NX, 1u, 0x80000000u, &res),
		 WT_OK);

	/* A narrower, deeper ROI still finds the same walls. */
	wall_tracker_defaults(&roi);
	roi.x0 = 120;
	roi.x1 = 135;
	roi.z0 = 100;
	roi.z1 = 400;
	roi.ant0 = 100;
	roi.ant1 = 220;
	roi.post0 = 280;
	roi.post1 = 400;
	roi.xstep = 1;
	roi.smooth = 9;
	CHECK_EQ(wall_tracker_scan_cost(&roi), 16u * 305u);
	CHECK_EQ(wall_tracker_configure(&wt, &roi), WT_OK);
	CHECK_EQ(wt.roi.x1, 135u);
	CHECK_EQ(wall_tracker_scan_loads(&wt, &roi), 16u * 305u);
	wt.use_lines = 1;
	CHECK_EQ(wall_tracker_scan_loads(&wt, &roi), 2u * 305u);
	wt.use_lines = 0;
	CHECK_EQ(wall_tracker_process(&wt, frame, NX, 2u, 0x81000000u, &res),
		 WT_OK);
	CHECK_EQ(res.ant_z, 160u);
	CHECK_EQ(res.post_z, 320u);
	CHECK_NEAR(res.diameter_q6, q6_diameter(160), 4);
}

/* ------------------------------------------------------------------------- */
/* Profile builder: bit-exact against the per-column reference                */
/* ------------------------------------------------------------------------- */
static uint32_t ref_mag(int32_t v)
{
	if (v < 0) {
		if (v == INT32_MIN)
			return 0x7FFFFFFFu;
		return (uint32_t)(-v);
	}
	return (uint32_t)v;
}

static uint64_t ref_square(int32_t v)
{
	uint32_t m = ref_mag(v);

	if (m > (1u << 20))
		m = 1u << 20;
	return (uint64_t)m * (uint64_t)m;
}

/* The original digit-by-digit isqrt, kept only as the reference the shipped
 * binary-search version must reproduce exactly. */
static uint32_t ref_isqrt(uint64_t n)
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

static void ref_profile(const wall_roi_t *r, uint32_t *out, uint32_t stride)
{
	uint32_t cols = (uint32_t)(r->x1 - r->x0) / r->xstep + 1u;
	uint32_t rows = (uint32_t)(r->z1 - r->z0) + 1u;
	uint32_t zi;
	uint32_t xi;

	for (zi = 0u; zi < rows; zi++)
		out[zi] = 0u;

	for (xi = 0u; xi < cols; xi++) {
		uint32_t x = (uint32_t)r->x0 + xi * r->xstep;
		uint64_t ring[5] = { 0u, 0u, 0u, 0u, 0u };
		uint64_t sum5 = 0u;

		for (zi = 0u; zi < rows + 4u; zi++) {
			int z = (int)r->z0 - 2 + (int)zi;
			uint64_t sq = 0u;

			if (z >= 0 && z < (int)NZ)
				sq = ref_square(frame[(uint32_t)z * stride + x]);

			sum5 += sq;
			if (zi >= 5u)
				sum5 -= ring[zi % 5u];
			ring[zi % 5u] = sq;

			if (zi >= 4u)
				out[zi - 4u] += ref_isqrt((sum5 + 2u) / 5u);
		}
	}

	for (zi = 0u; zi < rows; zi++)
		out[zi] = (out[zi] + cols / 2u) / cols;
}

static void test_profile_builder_equivalence(void)
{
	static uint32_t want[WT_PROFILE_MAX];
	static const struct {
		uint16_t x0, x1, xstep, z0, z1;
	} cases[] = {
		{ 112, 143, 2, 96, 384 },	/* the generic default, 4 lines */
		{ 112, 143, 1, 96, 384 },	/* all 32 columns, 4 lines     */
		{ 120, 135, 1, 280, 620 },	/* carotid window, 2 lines     */
		{ 116, 139, 3, 300, 340 },	/* columns skip inside a line  */
		{ 0, 7, 1, 0, 8 },		/* frame edge, 1 line          */
	};
	wall_tracker_t wt;
	wall_roi_t roi;
	wall_result_t res;
	unsigned c;
	int ul;
	uint32_t i;

	printf("== profile builder: line and word paths match the reference\n");

	synth_frame(150, 310, 0x1BADB002u);

	for (c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
		wall_tracker_defaults(&roi);
		roi.x0 = cases[c].x0;
		roi.x1 = cases[c].x1;
		roi.xstep = (uint8_t)cases[c].xstep;
		roi.z0 = cases[c].z0;
		roi.z1 = cases[c].z1;
		roi.ant0 = roi.z0;
		roi.ant1 = (uint16_t)(roi.z0 + (roi.z1 - roi.z0) / 3u);
		roi.post0 = (uint16_t)(roi.z0 + (roi.z1 - roi.z0) / 2u);
		roi.post1 = roi.z1;
		roi.min_span = 1;
		roi.max_span = (uint16_t)(roi.z1 - roi.z0);

		CHECK_EQ(wall_tracker_init(&wt, &roi, 231250000u), WT_OK);
		ref_profile(&roi, want, NX);

		for (ul = 0; ul < 2; ul++) {
			uint32_t rows = (uint32_t)(roi.z1 - roi.z0) + 1u;
			uint32_t bad = 0u;

			CHECK_EQ(wall_tracker_init(&wt, &roi, 231250000u),
				 WT_OK);
			wt.use_lines = (uint8_t)ul;
			CHECK_EQ(wall_tracker_process(&wt, frame, NX, 1u,
						      1000000u, &res) >= 0, 1);
			for (i = 0u; i < rows; i++)
				if (wt.profile[i] != want[i])
					bad++;
			CHECK_EQ(bad, 0u);
		}
	}
}

static void test_timebase_is_64_bit(void)
{
	wall_tracker_t wt;
	wall_result_t res;
	uint32_t hz = US_GTIMER_HZ;

	printf("== 64-bit timestamps: a 47 ms interval is 47000 us\n");

	synth_frame(150, 310, 0x600DF00Du);
	CHECK_EQ(wall_tracker_init(&wt, NULL, hz), WT_OK);

	/* 0.72 ms, the exact residue the 1 ms alias hid (166,555 counts). The
	 * old down-counter form reported 18,592,211 us for this interval. */
	CHECK_EQ(wall_tracker_process(&wt, frame, NX, 1u, 166555u, &res), 0);
	CHECK_EQ(res.interval_us_last, 0u);	/* first interval is a reference */

	CHECK_EQ(wall_tracker_process(&wt, frame, NX, 2u,
				      166555u + 166555u, &res), 0);
	CHECK_EQ(res.interval_us_last, 720u);

	/* 47 ms later: 47 * 231,250 = 10,868,750 ticks. */
	CHECK_EQ(wall_tracker_process(&wt, frame, NX, 3u,
				      166555u + 166555u + 10868750u, &res), 0);
	CHECK_EQ(res.interval_us_last, 47000u);

	/* And 17.2 ms, the N_pw = 1 frame period. */
	CHECK_EQ(wall_tracker_process(&wt, frame, NX, 4u,
				      166555u + 166555u + 10868750u + 3977500u,
				      &res), 0);
	CHECK_EQ(res.interval_us_last, 17200u);
	CHECK_EQ(wt.have_last_ticks, 1u);

	/* A 32-bit wrap of a hypothetical free-running counter is a small
	 * delta, not an 18 s one. */
	{
		wall_tracker_t wt2;

		CHECK_EQ(wall_tracker_init(&wt2, NULL, hz), WT_OK);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 1u,
					      0xFFFFFF00u, &res), 0);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 2u,
					      0x100000100u, &res), 0);
		/* 0x100000100 - 0xFFFFFF00 = 0x200 = 512 ticks = 2 us. */
		CHECK_EQ(res.interval_us_last, 2u);
	}
}

static void test_fits_and_read_cost(void)
{
	wall_tracker_t wt;
	wall_roi_t roi;
	wall_roi_t wide;

	printf("== read-cost model and the fabric race budget\n");

	/* Carotid ROI: 16 columns x 161 rows + the 5-row window = 165 words
	 * per column (2,640 words), four 32-byte lines per row. */
	wall_tracker_carotid_defaults(&roi);
	CHECK_EQ(roi.z0, 135u);
	CHECK_EQ(wall_tracker_init(&wt, &roi, US_GTIMER_HZ), WT_OK);
	CHECK_EQ(wall_tracker_scan_cost(&roi), 16u * 165u);
	CHECK_EQ(wall_tracker_scan_loads(&wt, &roi), 16u * 165u);

	/* No measurement: refuse to guess, so a mailbox command cannot stall
	 * the tracker. */
	CHECK_EQ(wall_tracker_fits(&wt, &roi), 0);

	/* 1.1 us per single word, 1.1 us per 8-word line (the measured shape
	 * on silicon): 660 line loads and WT_GUARD_US(135) = 2.90 ms of budget. */
	wall_tracker_set_read_cost(&wt, 1100u, 1100u, 1);
	CHECK_EQ(wt.use_lines, 1u);
	CHECK_EQ(wall_tracker_scan_loads(&wt, &roi), 4u * 165u);
	CHECK_EQ(wall_tracker_fits(&wt, &roi), 1);
	/* The first row actually read is z0 - 2 = 133, so the budget the
	 * wake-up is checked against is WT_GUARD_US(133) = 2.86 ms, and
	 * 500 us wake + 4 x 15.6 us rows = 562 us still fits with 2.3 ms to
	 * spare. The default carotid ROI must keep passing the tightened
	 * check. */
	CHECK_EQ(WT_GUARD_US(roi.z0 - 2u), 2860u);
	/* read 0.73 ms + compute 1.85 ms = 2.57 ms over 165 rows = 15.6 us/row,
	 * below the fabric's 20.48 us/row. */
	CHECK_EQ(wall_tracker_estimate_us(&wt, &roi), 2574u);
	CHECK_EQ(wall_tracker_estimate_us(&wt, &roi) / 165u, 15u);

	/* Same layout without line merging: 2,640 word loads = 2.9 ms of read
	 * alone, plus compute = 4.75 ms over 165 rows = 28.8 us/row, slower than
	 * the fabric's 20.48 us/row. The mode choice is what keeps the ROI
	 * inside the race budget; a platform where the line read does not merge
	 * must refuse this ROI, not silently run late. */
	wall_tracker_set_read_cost(&wt, 1100u, 8u * 1100u, 1);
	CHECK_EQ(wt.use_lines, 0u);
	CHECK_EQ(wt.lines_ok, 1u);
	CHECK_EQ(wall_tracker_fits(&wt, &roi), 0);

	/* A whole-depth ROI (8 lines wide, 768 rows) is inside WT_MAX_READS but
	 * can never finish before the fabric reaches row 0. This is the ROI
	 * shape that cost 2 frames in 3 on silicon. */
	wall_tracker_defaults(&wide);
	wide.x0 = 0;
	wide.x1 = 63;
	wide.xstep = 8;
	wide.z0 = 0;
	wide.z1 = 767;
	wide.ant0 = 0;
	wide.ant1 = 200;
	wide.post0 = 300;
	wide.post1 = 767;
	wide.min_span = 8;
	wide.max_span = 400;
	CHECK_EQ(wall_tracker_scan_cost(&wide), 8u * 772u);
	CHECK(wall_tracker_scan_cost(&wide) <= WT_MAX_READS);
	wall_tracker_set_read_cost(&wt, 1100u, 1100u, 1);
	CHECK_EQ(wt.use_lines, 1u);
	/* Row 0 is rewritten 200 us after FRAME_DONE; the wake-up alone is
	 * longer than that, so a ROI starting at row 0 is never safe. */
	CHECK_EQ(wall_tracker_fits(&wt, &wide), 0);

	/*
	 * The profile builder starts two rows above the ROI (wt_profile_build:
	 * z = z0 - 2 + zi over rows + 4), so the first accumulator row this
	 * scan reads is z0 - 2, and the fabric rewrites row z at
	 * WT_GUARD_US(z). The wake-up has to beat that row, not z0: z0 = 19
	 * gives WT_GUARD_US(19) = 580 us, but row 17 is rewritten at 540 us,
	 * while wake-up plus the four-row apron already takes 562 us. The old
	 * check accepted that ROI.
	 */
	{
		wall_roi_t edge;

		wall_tracker_defaults(&edge);
		edge.z0 = 19;
		edge.z1 = 99;
		edge.ant0 = 19;
		edge.ant1 = 40;
		edge.post0 = 50;
		edge.post1 = 99;
		edge.min_span = 8;
		edge.max_span = 80;
		wall_tracker_set_read_cost(&wt, 1100u, 1100u, 1);
		CHECK_EQ(WT_GUARD_US(19u), 580u);
		CHECK_EQ(WT_GUARD_US(17u), 540u);
		CHECK_EQ(wall_tracker_fits(&wt, &edge), 0);
	}

	/* The generic default starts at row 96 (2.1 ms of headroom) and sweeps
	 * at 15.6 us/row, so it fits; slow the read down and it does not. */
	wall_tracker_defaults(&roi);
	wall_tracker_set_read_cost(&wt, 1100u, 1100u, 1);
	CHECK_EQ(wall_tracker_fits(&wt, &roi), 1);
	wall_tracker_set_read_cost(&wt, 1100u, 8u * 1100u, 1);
	CHECK_EQ(wall_tracker_fits(&wt, &roi), 0);
	wall_tracker_set_read_cost(&wt, 200u, 200u, 1);
	CHECK_EQ(wall_tracker_fits(&wt, &roi), 1);

	/* z0 = 0 is refused even when every read is fast. */
	roi.z0 = 0;
	roi.ant0 = 0;
	CHECK_EQ(wall_tracker_fits(&wt, &roi), 0);
}

static void test_column_and_line_caps(void)
{
	wall_tracker_t wt;
	wall_roi_t roi;

	printf("== column and line caps\n");

	CHECK_EQ(wall_tracker_init(&wt, NULL, US_GTIMER_HZ), WT_OK);

	/* 33 columns is one past WT_MAX_COLS. */
	wall_tracker_defaults(&roi);
	roi.x0 = 100;
	roi.x1 = 132;
	roi.xstep = 1;
	CHECK_EQ(wall_tracker_scan_cost(&roi), 33u * 293u);
	CHECK_EQ(wall_tracker_configure(&wt, &roi), WT_ERR_TOO_LARGE);

	/* 32 selected columns spread over 32 lines is past WT_MAX_LINES. */
	wall_tracker_defaults(&roi);
	roi.x0 = 0;
	roi.x1 = 255;
	roi.xstep = 8;
	CHECK_EQ(wall_tracker_configure(&wt, &roi), WT_ERR_TOO_LARGE);

	/* Eight lines is allowed. */
	roi.x0 = 64;
	roi.x1 = 127;
	roi.xstep = 8;
	CHECK_EQ(wall_tracker_configure(&wt, &roi), WT_OK);
	CHECK_EQ(wt.nload, 8u);
	CHECK_EQ(wt.cols, 8u);

	/* The previous configuration survived every rejection. */
	CHECK_EQ(wt.roi.x0, 64u);
}

int main(void)
{
	printf("wall_tracker host test\n");

	test_defaults_and_validation();
	test_static_walls();
	test_depth_linearity();
	test_cardiac_cycle();
	test_low_contrast_holdover();
	test_real_carotid_profile();
	test_duplicate_and_gap();
	test_saturation_and_zero();
	test_roi_relocation();
	test_profile_builder_equivalence();
	test_timebase_is_64_bit();
	test_fits_and_read_cost();
	test_column_and_line_caps();

	if (failures != 0) {
		printf("FAILED wall_tracker: %d failure(s) in %d checks\n",
		       failures, checks);
		return 1;
	}

	printf("PASS wall_tracker: %d checks, integer-only Q10.6 path\n",
	       checks);
	return 0;
}
