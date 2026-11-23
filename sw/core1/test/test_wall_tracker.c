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

		/* 40 ms nominal frame interval; the private timer counts down.
		 * A 4000-count excursion is 10 us at 400 MHz. */
		if (i != 0) {
			ticks -= 16000000u;
			ticks -= jitter_pattern[(i - 1) % 4];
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

	rc = wall_tracker_process(&wt, frame, NX, 10u, 0x7F000000u, &res);
	CHECK_EQ(rc, 1);
	CHECK((res.flags & US_TRACK_FLAG_DUPLICATE) != 0u);
	CHECK((res.flags & US_TRACK_FLAG_HOLDOVER) != 0u);
	CHECK_EQ(res.frames_tracked, 1u);
	CHECK_EQ(res.frames_missed, 0u);

	/* Jump 10 -> 15: four frames were lost. */
	rc = wall_tracker_process(&wt, frame, NX, 15u, 0x7E000000u, &res);
	CHECK_EQ(rc, 0);
	CHECK_EQ(res.frames_tracked, 2u);
	CHECK_EQ(res.frames_missed, 4u);

	/* Wrap is still a difference, not an absolute comparison. A 32-bit
	 * counter that rolls over must look like one step, not 4 billion. */
	{
		wall_tracker_t wt2;

		CHECK_EQ(wall_tracker_init(&wt2, NULL, 400000000u), WT_OK);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 0xFFFFFFFEu,
					      0x80000000u, &res),
			 0);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 0xFFFFFFFFu,
					      0x7F000000u, &res),
			 0);
		CHECK_EQ(res.frames_missed, 0u);
		CHECK_EQ(wall_tracker_process(&wt2, frame, NX, 1u, 0x7E000000u,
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
	CHECK_EQ(wall_tracker_process(&wt, frame, NX, 2u, 0x7F000000u, &res),
		 WT_OK);
	CHECK_EQ(res.ant_z, 160u);
	CHECK_EQ(res.post_z, 320u);
	CHECK_NEAR(res.diameter_q6, q6_diameter(160), 4);
}

int main(void)
{
	printf("wall_tracker host test\n");

	test_defaults_and_validation();
	test_static_walls();
	test_depth_linearity();
	test_cardiac_cycle();
	test_low_contrast_holdover();
	test_duplicate_and_gap();
	test_saturation_and_zero();
	test_roi_relocation();

	if (failures != 0) {
		printf("FAILED wall_tracker: %d failure(s) in %d checks\n",
		       failures, checks);
		return 1;
	}

	printf("PASS wall_tracker: %d checks, integer-only Q10.6 path\n",
	       checks);
	return 0;
}
