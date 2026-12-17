// SPDX-License-Identifier: GPL-2.0-only
/*
 * cpwc_neon_test.cpp - checks the CPU baseline against known answers.
 *
 * The baseline exists to referee the RTL, so it has to be trustworthy on its
 * own terms. These tests pin down the things that are decidable without a
 * board: the delay law's shape, the fixed-point radix step, the accumulator
 * headroom, and that a point scatterer reconstructs to the pixel it was placed
 * at.
 *
 * What they cannot check here: the NEON path. This host is x86-64 and there is
 * no ARM cross toolchain in the repo yet, so __ARM_NEON is never defined. The
 * scalar path is the one that runs; the NEON block is a line-for-line mirror of
 * it, which is why the two are expected to be bit-identical and not merely
 * close. See the README for the gate that closes this gap.
 */
#include "cpwc_neon.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

int g_failures;

#define CHECK(cond)                                                          \
	do {                                                                 \
		if (!(cond)) {                                               \
			std::printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, \
				    #cond);                                  \
			g_failures++;                                        \
		}                                                            \
	} while (0)

#define CHECK_EQ(a, b)                                                       \
	do {                                                                 \
		auto _a = (a);                                               \
		auto _b = (b);                                               \
		if (!(_a == _b)) {                                           \
			std::printf("  FAIL %s:%d: %s == %s (%lld vs %lld)\n", \
				    __FILE__, __LINE__, #a, #b,              \
				    (long long)_a, (long long)_b);           \
			g_failures++;                                        \
		}                                                            \
	} while (0)

using us::CpwcBaseline;

/* FNV-1a over a beamformed volume. Printed so the scalar and NEON builds can be
 * compared bit for bit: the same source compiled for x86-64 and for ARM with
 * __ARM_NEON must produce the same number. */
uint64_t fnv1a(const void *data, size_t bytes)
{
	const uint8_t *p = static_cast<const uint8_t *>(data);
	uint64_t h = 1469598103934665603ull;

	for (size_t i = 0; i < bytes; ++i) {
		h ^= p[i];
		h *= 1099511628211ull;
	}
	return h;
}

int argmax_abs(const std::vector<int32_t> &v)
{
	int best = 0;

	for (size_t i = 1; i < v.size(); ++i)
		if (std::abs(v[i]) > std::abs(v[best]))
			best = static_cast<int>(i);
	return best;
}

/* --------------------------------------------------------------------- */
void test_npw_validation()
{
	for (int n : {1, 3, 5}) {
		CpwcBaseline bf(n);

		CHECK(bf.valid());
		CHECK_EQ(bf.n_pw(), n);
	}
	/* N_pw in {1,3,5} is a CSR field, not "any number 1..5". A baseline that
	 * silently accepted 2 or 4 would let a frame-rate claim be derived from
	 * a configuration the hardware cannot enter. */
	for (int n : {0, 2, 4, 6, -1}) {
		CpwcBaseline bf(n);

		CHECK(!bf.valid());
	}
}

void test_geometry()
{
	/* Lateral sampling spans the element centres exactly. */
	CHECK(std::fabs(CpwcBaseline::x_for_element(0) +
			CpwcBaseline::x_for_element(127)) < 1e-12);
	CHECK(std::fabs(CpwcBaseline::x_for_lateral(0) -
			CpwcBaseline::x_for_element(0)) < 1e-12);
	CHECK(std::fabs(CpwcBaseline::x_for_lateral(255) -
			CpwcBaseline::x_for_element(127)) < 1e-12);

	/* dz = 30 mm / 768 = 39.06 um, and lambda/4 at 7.8125 MHz = 49.28 um,
	 * so the ROI is properly sampled with 1.26x margin (ADR-0002 #1). */
	double dz = CpwcBaseline::z_for_depth(1) - CpwcBaseline::z_for_depth(0);
	double lambda = CpwcBaseline::kC / CpwcBaseline::kFc;

	CHECK(std::fabs(dz - 30e-3 / 768.0) < 1e-12);
	CHECK(dz <= lambda / 4.0);

	/* One depth slice is 128 contiguous int16 = 256 B = 16 x 64-bit beats:
	 * the burst shape F2S_0 relies on. */
	CHECK_EQ(CpwcBaseline::kElements * 2, 256);
}

void test_delay_shape()
{
	CpwcBaseline bf(1, 1.5);
	uint32_t seed = 12345;
	double prev = -1.0;

	/* Sample index must be non-decreasing with depth for the centre
	 * channel, and stay inside the 1792-sample record. */
	for (int d = 0; d < CpwcBaseline::kDepth; d += 8) {
		CpwcBaseline::Delay del =
			bf.delay_for(CpwcBaseline::kLateral / 2, d,
				     CpwcBaseline::kElements / 2);

		CHECK(del.index >= 0);
		CHECK(del.index < CpwcBaseline::kSamples - 1);
		CHECK(del.index >= prev);
		CHECK(del.frac_q6 >= 0 && del.frac_q6 < 64);
		CHECK(del.apod_q15 >= 0 && del.apod_q15 <= 32767);
		prev = del.index;
	}

	/* Mirror symmetry: pixel l mirrored to 255-l is the same distance from
	 * element 127-e, so the delay, the fraction and the apodisation all
	 * match exactly. (Line 127 is *not* the array centre - the 256 lines
	 * span the 127 element-centre pitches, so the centre falls between 127
	 * and 128.) */
	for (int l = 0; l < 32; ++l) {
		for (int e = 0; e < 32; e += 4) {
			CpwcBaseline::Delay a = bf.delay_for(l, 400, e);
			CpwcBaseline::Delay b = bf.delay_for(
				CpwcBaseline::kLateral - 1 - l, 400,
				CpwcBaseline::kElements - 1 - e);

			CHECK(a.index == b.index);
			CHECK(a.frac_q6 == b.frac_q6);
			CHECK(a.apod_q15 == b.apod_q15);
		}
	}

	/* Apodisation must actually taper: full weight at the centre channel,
	 * zero at the far edge for a shallow depth where the F-number aperture
	 * is narrower than the array. */
	CpwcBaseline::Delay centre = bf.delay_for(127, 100, 63);
	CpwcBaseline::Delay edge = bf.delay_for(127, 100, 0);

	/* Centre channel is essentially untapered (it is 75 um off the array
	 * centre, so not exactly 1.0), the far edge is fully rejected. */
	CHECK(centre.apod_q15 > 32000);
	CHECK(edge.apod_q15 == 0);

	/* A steered angle must shift the delays by the transmit term, and the
	 * result must stay non-negative (no -initial_times term to save it). */
	CpwcBaseline::Delay zero = bf.delay_for_angle(200, 300, 64, 0.0);
	CpwcBaseline::Delay left = bf.delay_for_angle(200, 300, 64, -0.2);
	CpwcBaseline::Delay right = bf.delay_for_angle(200, 300, 64, +0.2);

	CHECK(zero.index >= 0 && left.index >= 0 && right.index >= 0);
	CHECK(left.index != right.index);

	/* Determinism of the delay computation: same inputs, same bits. */
	for (int i = 0; i < 100; ++i) {
		CpwcBaseline::Delay a =
			bf.delay_for(seed % 256, (seed / 256) % 768, seed % 128);
		CpwcBaseline::Delay b =
			bf.delay_for(seed % 256, (seed / 256) % 768, seed % 128);

		CHECK(a.index == b.index && a.frac_q6 == b.frac_q6 &&
		      a.apod_q15 == b.apod_q15);
		seed = seed * 1103515245u + 12345u;
	}
}

void test_delay_law_absolute()
{
	/* Everything else in this file is self-consistent: the synthetic scene
	 * and the beamformer share one delay law, so a wrong law still focuses
	 * onto the pixel it was placed at. This test pins the absolute number of
	 * samples against the documented closed form (docs/ARCHITECTURE.md, *Delay
	 * law*):
	 *     delay = (sqrt((xp-xe)^2 + z^2) + z cos(theta)
	 *              + (xp - xc) sin(theta)) / c * fs
	 * An earlier revision of the baseline had (z + sqrt(...))/c and a
	 * -initial_times term; both are invisible to a self-consistent
	 * point-target test and both change the image. */
	const int l = 178;	/* +7.5 mm, so the receive leg is not axial */
	const int d = 300;
	const int e = 64;
	const double theta = 0.2;
	CpwcBaseline bf(1);
	const double zp = CpwcBaseline::z_for_depth(d);
	const double xp = CpwcBaseline::x_for_lateral(l);
	const double xe = CpwcBaseline::x_for_element(e);
	const double expect_samples =
		(std::sqrt((xp - xe) * (xp - xe) + zp * zp) +
		 zp * std::cos(theta) + xp * std::sin(theta)) /
		CpwcBaseline::kC * CpwcBaseline::kFs;
	CpwcBaseline::Delay del = bf.delay_for_angle(l, d, e, theta);
	const double got = del.index + del.frac_q6 / 64.0;

	std::printf("  delay(l=%d, d=%d, e=%d, theta=%.2f): %.4f samples "
		    "(documented %.4f)\n",
		    l, d, e, theta, got, expect_samples);

	/* The only slack is the 1/64-sample coordinate lattice on x and z plus
	 * the 1/64 index fraction, so 3/64 sample is generous — and 50 % is
	 * nowhere near it. */
	CHECK(std::fabs(got - expect_samples) <= 3.0 / 64.0);

	/* Broadside, centre channel: 2z/c, because the receive and transmit legs
	 * each carry z exactly once. The old extra-z law is 3z/c, i.e. 50 % off
	 * and five hundred times this window. */
	const double zp_mid = CpwcBaseline::z_for_depth(400);
	const double two_z = 2.0 * zp_mid / CpwcBaseline::kC * CpwcBaseline::kFs;
	CpwcBaseline::Delay mid = bf.delay_for_angle(128, 400, 64, 0.0);

	CHECK(std::fabs((mid.index + mid.frac_q6 / 64.0) - two_z) < 0.1);

	/* Positive theta travels toward +x, so the transmit leg is longer on the
	 * +x side of the aperture (docs/ARCHITECTURE.md, *Verification dataset*). */
	CpwcBaseline::Delay plus = bf.delay_for_angle(240, 400, 64, 0.2);
	CpwcBaseline::Delay minus = bf.delay_for_angle(240, 400, 64, -0.2);

	CHECK(plus.index > minus.index);
	CHECK(minus.index >= 0);
}

void test_point_target()
{
	const double zq = 0.020;	/* 20 mm */
	const int expect_depth =
		static_cast<int>((zq - CpwcBaseline::kZ0) / 30e-3 * 768.0);

	CpwcBaseline bf(1);
	std::vector<int32_t> vol(static_cast<size_t>(CpwcBaseline::kLateral) *
				 CpwcBaseline::kDepth);

	us::synthesize_point_target(bf, 0.0, zq);
	bf.beamform(vol.data());

	int peak = argmax_abs(vol);
	int lateral = peak % CpwcBaseline::kLateral;
	int depth = peak / CpwcBaseline::kLateral;

	std::printf("  peak: lateral %d, depth %d (expected ~128 / %d)\n",
		    lateral, depth, expect_depth);

	/* The centre line is between lines 127 and 128 (the array is centred on
	 * an even element count), and one pixel of slack is allowed for the
	 * pulse envelope. */
	CHECK(lateral >= 126 && lateral <= 129);
	CHECK(depth >= expect_depth - 3 && depth <= expect_depth + 3);

	/* The value must be a real peak, not a flat field: the peak has to stand
	 * well above the median magnitude. */
	int64_t sum = 0;
	for (int32_t v : vol)
		sum += std::abs(v);
	double mean = static_cast<double>(sum) / vol.size();

	CHECK(std::abs(vol[peak]) > 20.0 * mean);
}

void test_point_target_off_axis()
{
	/* A scatterer away from the centre line exercises the (xp-xe) term of
	 * the receive leg and, with a steered angle on the same frame, the
	 * transmit leg. A point placed at +7.5 mm / 25 mm must come back at the
	 * lateral line whose coordinate is +7.5 mm and at the row for 25 mm. */
	const double xq = 0.0075;
	const double zq = 0.025;
	const int expect_depth =
		static_cast<int>((zq - CpwcBaseline::kZ0) / 30e-3 * 768.0);
	const int expect_lateral = 178;	/* (7.5 + 19.05) / 38.1 * 255 = 177.7 */

	CpwcBaseline bf(1);
	std::vector<int32_t> vol(static_cast<size_t>(CpwcBaseline::kLateral) *
				 CpwcBaseline::kDepth);

	us::synthesize_point_target(bf, xq, zq);
	bf.beamform(vol.data());

	int peak = argmax_abs(vol);
	int lateral = peak % CpwcBaseline::kLateral;
	int depth = peak / CpwcBaseline::kLateral;

	std::printf("  off-axis peak: lateral %d, depth %d (expected ~%d / %d)\n",
		    lateral, depth, expect_lateral, expect_depth);

	CHECK(lateral >= expect_lateral - 2 && lateral <= expect_lateral + 2);
	CHECK(depth >= expect_depth - 3 && depth <= expect_depth + 3);

	int64_t sum = 0;
	for (int32_t v : vol)
		sum += std::abs(v);
	double mean = static_cast<double>(sum) / vol.size();

	CHECK(std::abs(vol[peak]) > 20.0 * mean);
}

void test_compounding_radix()
{
	/* Compounding must be exactly sum(acc_q26_6 >> 2), angle by angle. The
	 * 2-bit shift per angle is what keeps 5 angles inside int32; doing the
	 * sum at Q26.6 and scaling once would be a different (and overflow-
	 * prone) arithmetic. */
	const int n_pw = 3;

	CpwcBaseline bf(n_pw);
	std::vector<int32_t> compound(static_cast<size_t>(CpwcBaseline::kLateral) *
				      CpwcBaseline::kDepth);
	std::vector<int32_t> per_angle(compound.size());
	std::vector<int32_t> sum(compound.size(), 0);
	std::vector<int32_t> last(compound.size());

	us::synthesize_point_target(bf, 0.0, 0.020);

	/* Three distinct angles, so the sum is not a trivial 3x. */
	bf.set_theta(0, -0.10);
	bf.set_theta(1, 0.0);
	bf.set_theta(2, 0.10);

	bf.beamform(compound.data(), last.data());

	for (int a = 0; a < n_pw; ++a) {
		bf.beamform_angle(a, per_angle.data());
		for (size_t i = 0; i < compound.size(); ++i)
			sum[i] += per_angle[i] >> CpwcBaseline::kRadixStep;
		if (a == n_pw - 1)
			CHECK(std::memcmp(last.data(), per_angle.data(),
					  compound.size() * sizeof(int32_t)) == 0);
	}

	CHECK(std::memcmp(sum.data(), compound.data(),
			  compound.size() * sizeof(int32_t)) == 0);

	/* Q28.4 of three distinct angles must differ from a single-angle run:
	 * otherwise the angle table is not reaching the delay law. */
	CpwcBaseline single(1);
	std::vector<int32_t> one(compound.size());

	us::synthesize_point_target(single, 0.0, 0.020);
	single.beamform(one.data());
	CHECK(std::memcmp(one.data(), compound.data(),
			  compound.size() * sizeof(int32_t)) != 0);
}

void test_headroom()
{
	/* Worst case in the arithmetic, not in the signal: every channel at
	 * full scale with unity apodisation. |v| < 2^19 (Q15.4 of an int16
	 * stays inside its endpoints) and |apod| < 2^15, so each channel
	 * contributes < 2^21 in Q26.6 and 128 of them are < 2^28. This is the
	 * property the fabric's Q26.6 accumulator relies on. */
	const int64_t per_channel = (static_cast<int64_t>(524288) * 32767) >> 13;
	const int64_t worst = per_channel * 128;

	std::printf("  Q26.6 worst case: %lld (int32 max %lld)\n",
		    (long long)worst, 2147483647LL);
	CHECK(worst < 2147483647LL);

	/* And the radix step: five angles at that bound, at Q28.4. */
	CHECK((worst >> CpwcBaseline::kRadixStep) * 5 < 2147483647LL);
}

void test_determinism()
{
	CpwcBaseline bf(1);
	std::vector<int32_t> a(static_cast<size_t>(CpwcBaseline::kLateral) *
			       CpwcBaseline::kDepth);
	std::vector<int32_t> b(a.size());

	us::synthesize_point_target(bf, 0.004, 0.018);
	bf.beamform(a.data());
	bf.beamform(b.data());
	CHECK(std::memcmp(a.data(), b.data(), a.size() * sizeof(int32_t)) == 0);

	/* And a fresh instance with identical inputs matches: no hidden state,
	 * no address-dependent behaviour. */
	CpwcBaseline bf2(1);

	us::synthesize_point_target(bf2, 0.004, 0.018);
	std::vector<int32_t> c(a.size());

	bf2.beamform(c.data());
	CHECK(std::memcmp(a.data(), c.data(), a.size() * sizeof(int32_t)) == 0);

	/* Scalar and NEON must agree bit for bit; compare this line across
	 * builds (see the README). */
	std::printf("  volume checksum (x=4 mm, z=18 mm): %016llx\n",
		    (unsigned long long)fnv1a(a.data(),
					      a.size() * sizeof(int32_t)));
}

void test_simd_path_status()
{
#ifdef __ARM_NEON
	std::printf("  NEON path: COMPILED (arm_neon.h present)\n");
#else
	std::printf("  NEON path: not compiled (host is not ARM); scalar path "
		    "under test\n");
#endif
}

}  // namespace

int main()
{
	std::printf("== N_pw validation\n");
	test_npw_validation();

	std::printf("== geometry\n");
	test_geometry();

	std::printf("== delay law\n");
	test_delay_shape();

	std::printf("== delay law vs the documented form\n");
	test_delay_law_absolute();

	std::printf("== point target\n");
	test_point_target();

	std::printf("== point target, off axis\n");
	test_point_target_off_axis();

	std::printf("== compounding radix step\n");
	test_compounding_radix();

	std::printf("== accumulator headroom\n");
	test_headroom();

	std::printf("== determinism\n");
	test_determinism();

	std::printf("== SIMD status\n");
	test_simd_path_status();

	if (g_failures == 0) {
		std::printf("PASS cpwc_neon: 10 cases\n");
		return 0;
	}
	std::printf("FAILED cpwc_neon: %d assertion(s)\n", g_failures);
	return 1;
}
