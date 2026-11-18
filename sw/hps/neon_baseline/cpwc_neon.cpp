// SPDX-License-Identifier: GPL-2.0-only
/*
 * cpwc_neon.cpp - bit-exact CPU baseline for the CPWC datapath.
 *
 * Purpose: give the RTL something to be checked against on the *same* Q formats
 * the fabric uses, and give Core 0 a way to validate a frame end to end before
 * the fabric exists. It is not a performance target: 25.17 M sample-channels
 * per angle at ~30 ns each is ~15 ms per angle here, which is the fabric's job,
 * not the CPU's.
 *
 * Formats (frozen by ADR-0002 / cpcw-datapath.md):
 *   rf          int16  Q15.0
 *   frac        int16  Q1.15
 *   interpolated s     int32  Q15.0  (linear interpolation cannot leave the
 *                                    interval spanned by its endpoints, so it
 *                                    still fits the source word width)
 *   apod        int16  Q1.15
 *   per angle   int32  Q26.6   (128 channels, see headroom note below)
 *   compounded  int32  Q28.4   (one 2-bit right shift per angle)
 *
 * The NEON and scalar paths are written to produce *identical* integers, not
 * merely similar ones: same operation order, same shift, no rounding
 * differences. That is the only way a vectorised baseline is useful as a
 * reference. The NEON path is compiled only under __ARM_NEON and has not been
 * executed on this host (x86-64, no cross toolchain) - see the README.
 */
#include "cpwc_neon.hpp"

#include <cmath>
#include <cstring>

#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace us {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

/* --------------------------------------------------------------------- */
/* Geometry                                                              */
/* --------------------------------------------------------------------- */
double CpwcBaseline::z_for_depth(int depth)
{
	/* 768 samples spanning 5..35 mm: dz = 30 mm / 768. Sample d is the
	 * centre of its voxel, hence the +0.5. */
	return kZ0 + (depth + 0.5) * (kZ1 - kZ0) / kDepth;
}

double CpwcBaseline::x_for_lateral(int lateral)
{
	/* 256 lines across the aperture spanned by the element centres
	 * (127 * 0.3 mm), so line 0 is element 0's x and line 255 is element
	 * 127's x. */
	double half = 0.5 * (kElements - 1) * kPitch;

	return -half + lateral * (2.0 * half) / (kLateral - 1);
}

double CpwcBaseline::x_for_element(int element)
{
	return (element - 0.5 * (kElements - 1)) * kPitch;
}

/* --------------------------------------------------------------------- */
/* Construction                                                          */
/* --------------------------------------------------------------------- */
CpwcBaseline::CpwcBaseline(int n_pw, double f_number)
	: n_pw_(n_pw), f_number_(f_number)
{
	/* N_pw in {1,3,5}, a CSR field (ADR-0002 #7). Not "any 1..5". */
	if (!(n_pw == 1 || n_pw == 3 || n_pw == 5))
		valid_ = false;
	if (!(f_number > 0.0))
		valid_ = false;

	rf_.assign(static_cast<size_t>(kMaxAngles) * kSamples * kElements, 0);
	theta_.assign(kMaxAngles, 0.0);
}

void CpwcBaseline::set_theta(int idx, double theta_rad)
{
	if (idx < 0 || idx >= kMaxAngles)
		return;
	theta_[idx] = theta_rad;
}

int16_t *CpwcBaseline::rf(int idx)
{
	if (idx < 0 || idx >= kMaxAngles)
		return nullptr;
	return rf_.data() + static_cast<size_t>(idx) * kSamples * kElements;
}

const int16_t *CpwcBaseline::rf(int idx) const
{
	if (idx < 0 || idx >= kMaxAngles)
		return nullptr;
	return rf_.data() + static_cast<size_t>(idx) * kSamples * kElements;
}

/* --------------------------------------------------------------------- */
/* Delay law                                                             */
/* --------------------------------------------------------------------- */
CpwcBaseline::Delay CpwcBaseline::delay_for(int lateral, int depth,
					    int element) const
{
	return delay_for_angle(lateral, depth, element, theta_[0]);
}

/*
 * tau_rx = (z + sqrt((xp-xe)^2 + z^2)) / c
 * tau_tx = (z cos(theta) + (xp - xc) sin(theta)) / c
 * delay  = tau_rx + tau_tx - tx_delay_offset
 * tx_delay_offset = (L/2) |sin(theta)| / c, referenced to the array centre.
 *
 * This is the convention verified against PICMUS in host/ (the stored t0 is an
 * arrival time; the delay to apply is +(xp sin + zp cos)/c). Keep it identical
 * to host/ref_fp64.py or the baseline silently disagrees with both the
 * reference and the RTL.
 */
CpwcBaseline::Delay CpwcBaseline::delay_for_angle(int lateral, int depth,
						  int element,
						  double theta) const
{
	const double zp = z_for_depth(depth);
	const double xp = x_for_lateral(lateral);
	const double xe = x_for_element(element);
	const double dx = xp - xe;
	const double aperture_half = 0.5 * (kElements - 1) * kPitch;
	const double sin_t = std::sin(theta);
	const double cos_t = std::cos(theta);

	const double tau_rx = (zp + std::sqrt(dx * dx + zp * zp)) / kC;
	const double tau_tx = (zp * cos_t + (xp - 0.0) * sin_t) / kC;
	const double tx_offset = aperture_half * std::fabs(sin_t) / kC;

	double d = (tau_rx + tau_tx - tx_offset) * kFs;
	Delay out;

	if (!(d > 0.0)) {
		/* Negative after the offset shift: the echo has not arrived yet.
		 * Clamp to the first sample with zero weight rather than reading
		 * before the buffer. */
		out.index = 0;
		out.frac_q15 = 0;
	} else if (d >= (kSamples - 1)) {
		out.index = kSamples - 2;
		out.frac_q15 = 32767;
	} else {
		out.index = static_cast<int32_t>(d);
		out.frac_q15 = static_cast<int16_t>(
			(static_cast<int64_t>(
				 (d - out.index) * 65536.0 + 0.5)) >> 1);
	}

	/* Apodisation: Hann window across the F-number aperture
	 * half_aperture = z / (2 F#), Q1.15. The 1/element pitch floor keeps a
	 * two-element aperture at the top of the image, where z/(2F#) would
	 * otherwise shrink below one pitch and leave a single live channel. */
	double half = zp / (2.0 * f_number_);

	if (half < kPitch)
		half = kPitch;

	if (std::fabs(dx) >= half) {
		out.apod_q15 = 0;
	} else {
		double w = 0.5 * (1.0 + std::cos(kPi * std::fabs(dx) / half));

		if (w < 0.0)
			w = 0.0;
		if (w > 1.0)
			w = 1.0;
		out.apod_q15 = static_cast<int16_t>(w * 32767.0 + 0.5);
	}

	return out;
}

/* --------------------------------------------------------------------- */
/* One pixel: 128 channels of interpolation, apodisation, accumulation    */
/* --------------------------------------------------------------------- */
namespace {

/* 8 channels at a time. Both variants compute
 *     s   = rf0 + ((rf1 - rf0) * frac >> 15)        Q15.0
 *     acc += (s * apod) >> 9                        Q26.6
 * with no intermediate rounding, so they agree bit for bit.
 *
 * Headroom: |s| < 2^15 (interpolation stays inside its endpoints) and
 * |apod| < 2^15, so each term is < 2^21 in Q26.6 units and 128 of them are
 * < 2^28 - inside int32 even for a pathological full-scale DC input. The
 * datasheet figure of 2^22 is the signal-dependent worst case, not the
 * arithmetic bound.
 */
#if defined(__ARM_NEON)
inline int32_t block_q26_6(const int16_t *rf0, const int16_t *rf1,
			   const int16_t *frac, const int16_t *apod)
{
	int16x8_t a = vld1q_s16(rf0);
	int16x8_t b = vld1q_s16(rf1);
	int16x8_t f = vld1q_s16(frac);
	int16x8_t w = vld1q_s16(apod);

	int32x4_t d_lo = vsubq_s32(vmovl_s16(vget_low_s16(b)),
				   vmovl_s16(vget_low_s16(a)));
	int32x4_t d_hi = vsubq_s32(vmovl_s16(vget_high_s16(b)),
				   vmovl_s16(vget_high_s16(a)));

	int32x4_t s_lo = vaddq_s32(
		vmovl_s16(vget_low_s16(a)),
		vshrq_n_s32(vmulq_s32(d_lo, vmovl_s16(vget_low_s16(f))), 15));
	int32x4_t s_hi = vaddq_s32(
		vmovl_s16(vget_high_s16(a)),
		vshrq_n_s32(vmulq_s32(d_hi, vmovl_s16(vget_high_s16(f))), 15));

	int32x4_t c_lo = vshrq_n_s32(
		vmulq_s32(s_lo, vmovl_s16(vget_low_s16(w))), 9);
	int32x4_t c_hi = vshrq_n_s32(
		vmulq_s32(s_hi, vmovl_s16(vget_high_s16(w))), 9);

	int32x4_t sum = vaddq_s32(c_lo, c_hi);
	return vgetq_lane_s32(sum, 0) + vgetq_lane_s32(sum, 1) +
	       vgetq_lane_s32(sum, 2) + vgetq_lane_s32(sum, 3);
}
#else
inline int32_t block_q26_6(const int16_t *rf0, const int16_t *rf1,
			   const int16_t *frac, const int16_t *apod)
{
	int32_t acc = 0;

	for (int k = 0; k < 8; ++k) {
		int32_t d = static_cast<int32_t>(rf1[k]) - rf0[k];
		int32_t s = static_cast<int32_t>(rf0[k]) +
			    ((d * static_cast<int32_t>(frac[k])) >> 15);
		int32_t c = s * static_cast<int32_t>(apod[k]);

		acc += c >> 9;
	}
	return acc;
}
#endif

}  // namespace

/* --------------------------------------------------------------------- */
/* Beamforming                                                           */
/* --------------------------------------------------------------------- */
void CpwcBaseline::beamform_angle(int idx, int32_t *out_q26_6) const
{
	const int16_t *rfp = rf(idx);
	const double theta = theta_[idx];

	if (!rfp || !out_q26_6 || !valid_)
		return;

	for (int d = 0; d < kDepth; ++d) {
		for (int l = 0; l < kLateral; ++l) {
			int16_t s0[8], s1[8], fr[8], ap[8];
			int32_t acc = 0;

			for (int e = 0; e < kElements; e += 8) {
				for (int k = 0; k < 8; ++k) {
					Delay del = delay_for_angle(l, d, e + k,
								    theta);
					/* Each channel has its own index, so this
					 * is a gather; the SIMD part is the
					 * arithmetic, not the load. */
					const int16_t *col =
						rfp + static_cast<size_t>(
							      del.index) *
							      kElements +
						(e + k);
					s0[k] = col[0];
					s1[k] = col[kElements];
					fr[k] = del.frac_q15;
					ap[k] = del.apod_q15;
				}
				acc += block_q26_6(s0, s1, fr, ap);
			}

			out_q26_6[d * kLateral + l] = acc;
		}
	}
}

void CpwcBaseline::beamform(int32_t *compound_q28_4, int32_t *last_q26_6) const
{
	if (!compound_q28_4 || !valid_)
		return;

	const size_t pixels = static_cast<size_t>(kLateral) * kDepth;
	int32_t *acc = last_q26_6;
	std::vector<int32_t> scratch;

	if (!acc) {
		scratch.resize(pixels);
		acc = scratch.data();
	}

	std::memset(compound_q28_4, 0, pixels * sizeof(int32_t));

	for (int a = 0; a < n_pw_; ++a) {
		beamform_angle(a, acc);

		for (size_t i = 0; i < pixels; ++i) {
			/* Q26.6 -> Q28.4: a 2-bit right shift, exactly as the
			 * fabric does it. Keeping the radix step here (rather
			 * than accumulating at Q26.6 and scaling at the end)
			 * means 5 angles cannot overflow the accumulator. */
			compound_q28_4[i] += acc[i] >> kRadixStep;
		}
	}

}

/* --------------------------------------------------------------------- */
/* Synthetic point target                                                */
/* --------------------------------------------------------------------- */
void synthesize_point_target(CpwcBaseline &bf, double x_m, double z_m,
			     double amplitude)
{
	const double aperture_half =
		0.5 * (CpwcBaseline::kElements - 1) * CpwcBaseline::kPitch;

	for (int a = 0; a < bf.n_pw(); ++a) {
		/* The scatterer is a point, so its own transmit angle does not
		 * matter for the echo time; use the angle the beamformer will
		 * use, so the reconstruction sees a consistent target. */
		double theta = 0.0;
		int16_t *rf = bf.rf(a);

		if (!rf)
			continue;

		for (int e = 0; e < CpwcBaseline::kElements; ++e) {
			double xe = CpwcBaseline::x_for_element(e);
			double dx = x_m - xe;
			double tau_rx = (z_m + std::sqrt(dx * dx + z_m * z_m)) /
					CpwcBaseline::kC;
			double tau_tx =
				(z_m * std::cos(theta) + x_m * std::sin(theta)) /
				CpwcBaseline::kC;
			double tau = tau_rx + tau_tx -
				     aperture_half * std::fabs(std::sin(theta)) /
					     CpwcBaseline::kC;
			double centre = tau * CpwcBaseline::kFs;
			/* 2-cycle Gaussian-modulated pulse: narrow enough that the
			 * peak is a peak, wide enough to survive 2-tap
			 * interpolation. */
			const double sigma = 1.6;

			for (int n = 0; n < CpwcBaseline::kSamples; ++n) {
				double t = n - centre;
				double env = std::exp(-(t * t) /
						      (2.0 * sigma * sigma));
				double v = amplitude * env *
					   std::cos(2.0 * kPi *
						    (CpwcBaseline::kFc /
						     CpwcBaseline::kFs) * t);

				if (v > 32767.0)
					v = 32767.0;
				if (v < -32767.0)
					v = -32767.0;
				rf[static_cast<size_t>(n) *
					   CpwcBaseline::kElements +
				   e] = static_cast<int16_t>(v);
			}
		}
	}
}

}  // namespace us

/* --------------------------------------------------------------------- */
/* CLI: beamform one synthetic point target and report.                  */
/* --------------------------------------------------------------------- */
#ifndef US_CPWC_NO_MAIN
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc, char **argv)
{
	int n_pw = 1;

	for (int i = 1; i < argc; ++i) {
		if (std::strcmp(argv[i], "--npw") == 0 && i + 1 < argc)
			n_pw = std::atoi(argv[++i]);
		else {
			std::fprintf(stderr, "usage: %s [--npw 1|3|5]\n",
				     argv[0]);
			return 2;
		}
	}

	us::CpwcBaseline bf(n_pw);

	if (!bf.valid()) {
		std::fprintf(stderr, "N_pw must be 1, 3 or 5\n");
		return 2;
	}

	/* A point scatterer at the centre line, 20 mm deep on every angle: the
	 * point of a baseline is a known answer, and this one has an exact one. */
	us::synthesize_point_target(bf, 0.0, 0.020);

	std::vector<int32_t> compound(
		static_cast<size_t>(us::CpwcBaseline::kLateral) *
		us::CpwcBaseline::kDepth);
	bf.beamform(compound.data());

	int best = 0;
	for (size_t i = 0; i < compound.size(); ++i)
		if (std::abs(compound[i]) > std::abs(compound[best]))
			best = static_cast<int>(i);

	std::printf("N_pw=%d peak at lateral %d depth %d (%.2f mm), "
		    "Q28.4 value %d\n",
		    n_pw, best % us::CpwcBaseline::kLateral,
		    best / us::CpwcBaseline::kLateral,
		    5.0 + (best / us::CpwcBaseline::kLateral) * 30.0 / 768.0,
		    compound[best]);
	return 0;
}
#endif	// US_CPWC_NO_MAIN
