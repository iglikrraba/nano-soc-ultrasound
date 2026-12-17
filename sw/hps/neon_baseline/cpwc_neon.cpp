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
 * Formats (frozen by ADR-0002 / docs/ARCHITECTURE.md, ratified for software by
 * ADR-0003):
 *   rf          int16  Q15.0
 *   x           int16  Q9.6   (±511.98 samples)
 *   z           uint16 UQ10.6 (0 … 1,023.98 samples)
 *   cos/sin     —      Q2.21
 *   index       —      UQ12.6 (integer tap + 6-bit fraction)
 *   rf_i        —      Q15.4  (2-tap linear, 64-step fraction)
 *   apod        int16  Q1.15
 *   per angle   int32  Q26.6   (128 channels, see headroom note below)
 *   compounded  int32  Q28.4   (one 2-bit right shift per angle)
 *
 * The NEON and scalar paths are written to produce *identical* integers, not
 * merely similar ones: same operation order, same shift, same rounding. That is
 * the only way a vectorised baseline is useful as a reference. The NEON path is
 * compiled only under __ARM_NEON.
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

/* 1/64-sample lattice, the accuracy limit ratified in docs/ARCHITECTURE.md. */
constexpr int kCoordFrac = 6;	/* Q9.6 / UQ10.6 coordinate LSB */
constexpr int kCosFrac = 21;	/* Q2.21 cos/sin coefficients   */
constexpr int kIdxFrac = 6;	/* UQ12.6 sample index fraction */

/* Metres -> 1/64-sample units, rounded once. This is the only place a float
 * becomes a coordinate, and it is exactly what host/ref_fixed.py `_q6()` does
 * (there: np.round(metres * fs / c * 64)). */
int64_t coord_q6(double metres)
{
	return static_cast<int64_t>(std::llround(metres *
						 (CpwcBaseline::kFs /
						  CpwcBaseline::kC) *
						 (1 << kCoordFrac)));
}

/* Integer square root, rounded to nearest. Mirrors the 17-stage non-restoring
 * core in rtl/dsp/sqrt_pipe.vhd, whose last stage holds the exact remainder so
 * that rounding is `rem > root` — same rule as host/ref_fixed.py `isqrt()`. */
uint64_t isqrt_round(uint64_t radicand)
{
	if (radicand == 0)
		return 0;

	uint64_t r =
		static_cast<uint64_t>(std::sqrt(static_cast<double>(radicand)));

	/* The double estimate is within one either way for radicands < 2^33;
	 * the loops make the result exact rather than merely close. */
	while ((r + 1) * (r + 1) <= radicand)
		++r;
	while (r * r > radicand)
		--r;

	return (radicand - r * r) > r ? r + 1 : r;
}

/* Q2.21 coefficient, one rounding per angle (ref_fixed `_angle_q21`). */
int64_t angle_q21(double trig)
{
	return std::llround(trig * static_cast<double>(1 << kCosFrac));
}
}  // namespace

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
 * tau_rx = sqrt((xp-xe)^2 + z^2) / c
 * tau_tx = (z cos(theta) + (xp - xc) sin(theta)) / c
 * delay  = tau_rx + tau_tx
 *
 * There is no separate z in tau_rx: the transmit leg is already in tau_tx, and
 * an earlier revision here had (z + sqrt(...))/c, which double-counts the axial
 * path by 50 % at broadside. There is no -initial_times either: the record's
 * time base has sample 0 at the wavefront crossing z = 0 (ADR-0002 amendment,
 * docs/ARCHITECTURE.md *Verification dataset*), so subtracting it would shift every
 * angle by up to 3.41 us and destroy coherent compounding.
 *
 * Geometry, coefficients and rounding are the ratified fixed-point ones, so this
 * function and host/ref_fixed.py agree sample for sample: x is Q9.6, z is
 * UQ10.6 (1/64 sample), cos/sin are Q2.21, and the index is UQ12.6.
 */
CpwcBaseline::Delay CpwcBaseline::delay_for_angle(int lateral, int depth,
						  int element,
						  double theta) const
{
	const int64_t zp_q6 = coord_q6(z_for_depth(depth));
	const int64_t xp_q6 = coord_q6(x_for_lateral(lateral));
	const int64_t xe_q6 = coord_q6(x_for_element(element));
	const int64_t dx_q6 = xp_q6 - xe_q6;

	/* Receive leg: sqrt(dx^2 + z^2) in Q6 samples. 33-bit radicand. */
	const uint64_t radicand = static_cast<uint64_t>(dx_q6 * dx_q6) +
				  static_cast<uint64_t>(zp_q6 * zp_q6);
	const int64_t rx_q6 = static_cast<int64_t>(isqrt_round(radicand));

	/* Transmit leg: z cos(theta) + (xp - xc) sin(theta), Q2.21 -> Q6,
	 * rounded by +2^20 before the >> 21. xc is the array centre, which is
	 * 0 for a symmetric aperture. */
	const int64_t cos_q21 = angle_q21(std::cos(theta));
	const int64_t sin_q21 = angle_q21(std::sin(theta));
	const int64_t tx_q6 = (zp_q6 * cos_q21 + xp_q6 * sin_q21 +
			       (1 << (kCosFrac - 1))) >>
			      kCosFrac;

	const int64_t s_q6 = rx_q6 + tx_q6;
	Delay out;

	if (s_q6 < 0) {
		/* Cannot happen with this geometry (rx >= 0 and tx >= 0 inside
		 * ±16°), but a negative index would read before the record. */
		out.index = 0;
		out.frac_q6 = 0;
	} else if (s_q6 >= static_cast<int64_t>(kSamples - 1) << kIdxFrac) {
		/* The interpolator needs tap and tap+1, so the last usable
		 * integer index is kSamples - 2. */
		out.index = kSamples - 2;
		out.frac_q6 = (1 << kIdxFrac) - 1;
	} else {
		out.index = static_cast<int32_t>(s_q6 >> kIdxFrac);
		out.frac_q6 = static_cast<int16_t>(s_q6 &
						  ((1 << kIdxFrac) - 1));
	}

	/* Apodisation: Hann window across the F-number aperture
	 * half_aperture = z / (2 F#), Q1.15. The 1/element pitch floor keeps a
	 * two-element aperture at the top of the image, where z/(2F#) would
	 * otherwise shrink below one pitch and leave a single live channel.
	 *
	 * This is the float control path, not the fabric's 64-entry Q1.15 LUT
	 * times the row z-gain: ref_fixed bakes both into one Q1.15 weight. The
	 * test harness applies the same control to the float image instead of
	 * quantising it, which is why it compares shapes and not LSBs. */
	const double zp = z_for_depth(depth);
	const double dx = x_for_lateral(lateral) - x_for_element(element);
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

/* 8 channels at a time. Both variants compute exactly
 *     v    = (a*16) + (((b - a) * frac_q6 + 2) >> 2)        Q15.4
 *     acc += (v * apod + (1 << 12)) >> 13                    Q26.6
 * which is host/ref_fixed.py `interp_q4()` and its `ACC_FRAC` shift, term for
 * term: the same relation, rewritten so the intermediate products stay inside
 * int32. Rounding happens in both places, as docs/ARCHITECTURE.md requires — a
 * truncating shift is a systematic gain error, not a harmless range shift.
 *
 * Headroom: |v| < 2^19 (Q15.4 of an int16 stay inside the endpoints) and
 * |apod| < 2^15, so v*apod needs the 64-bit product; after the >> 13 each
 * channel contributes < 2^22 in Q26.6 and 128 of them are < 2^29 — inside
 * int32 even for a pathological full-scale DC input. The datasheet figure of
 * 2^22 is the signal-dependent worst case, not the arithmetic bound.
 */
inline int32_t interp_q4(int32_t a, int32_t b, int32_t frac_q6)
{
	/* = (a*(32768 - f15) + b*f15 + 1024) >> 11, f15 = frac_q6 << 9; the
	 * 512 factor is divided out first so every term stays in int32. */
	return (a << 4) + ((((b - a) * frac_q6) + 2) >> 2);
}

#if defined(__ARM_NEON)
inline int32_t block_q26_6(const int16_t *rf0, const int16_t *rf1,
			   const int16_t *frac, const int16_t *apod)
{
	int16x8_t a = vld1q_s16(rf0);
	int16x8_t b = vld1q_s16(rf1);
	int16x8_t f = vld1q_s16(frac);
	int16x8_t w = vld1q_s16(apod);

	int32x4_t a_lo = vmovl_s16(vget_low_s16(a));
	int32x4_t a_hi = vmovl_s16(vget_high_s16(a));
	int32x4_t f_lo = vmovl_s16(vget_low_s16(f));
	int32x4_t f_hi = vmovl_s16(vget_high_s16(f));

	int32x4_t d_lo = vsubq_s32(vmovl_s16(vget_low_s16(b)), a_lo);
	int32x4_t d_hi = vsubq_s32(vmovl_s16(vget_high_s16(b)), a_hi);

	int32x4_t v_lo = vaddq_s32(
		vshlq_n_s32(a_lo, 4),
		vshrq_n_s32(vaddq_s32(vmulq_s32(d_lo, f_lo),
				      vdupq_n_s32(2)),
			    2));
	int32x4_t v_hi = vaddq_s32(
		vshlq_n_s32(a_hi, 4),
		vshrq_n_s32(vaddq_s32(vmulq_s32(d_hi, f_hi),
				      vdupq_n_s32(2)),
			    2));

	int32x4_t w_lo = vmovl_s16(vget_low_s16(w));
	int32x4_t w_hi = vmovl_s16(vget_high_s16(w));

	const int64x2_t rnd = vdupq_n_s64(1 << 12);

	int64x2_t p0 = vaddq_s64(vmull_s32(vget_low_s32(v_lo),
					   vget_low_s32(w_lo)),
				 rnd);
	int64x2_t p1 = vaddq_s64(vmull_s32(vget_high_s32(v_lo),
					   vget_high_s32(w_lo)),
				 rnd);
	int64x2_t p2 = vaddq_s64(vmull_s32(vget_low_s32(v_hi),
					   vget_low_s32(w_hi)),
				 rnd);
	int64x2_t p3 = vaddq_s64(vmull_s32(vget_high_s32(v_hi),
					   vget_high_s32(w_hi)),
				 rnd);

	/* (v*apod + 4096) >> 13 fits int32, so the narrowing is exact. */
	int32x4_t c_lo = vcombine_s32(
		vmovn_s64(vshrq_n_s64(p0, 13)),
		vmovn_s64(vshrq_n_s64(p1, 13)));
	int32x4_t c_hi = vcombine_s32(
		vmovn_s64(vshrq_n_s64(p2, 13)),
		vmovn_s64(vshrq_n_s64(p3, 13)));

	int32x4_t sum = vaddq_s32(c_lo, c_hi);
	int32x2_t half_sum =
		vadd_s32(vget_low_s32(sum), vget_high_s32(sum));
	int32x2_t total = vpadd_s32(half_sum, half_sum);

	return vget_lane_s32(total, 0);
}
#else
inline int32_t block_q26_6(const int16_t *rf0, const int16_t *rf1,
			   const int16_t *frac, const int16_t *apod)
{
	int32_t acc = 0;

	for (int k = 0; k < 8; ++k) {
		int32_t v = interp_q4(rf0[k], rf1[k], frac[k]);

		acc += static_cast<int32_t>(
			((static_cast<int64_t>(v) * apod[k]) + (1 << 12)) >>
			13);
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
					fr[k] = del.frac_q6;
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
			/* Same delay law as delay_for_angle(): the receive
			 * leg is sqrt(dx^2 + z^2)/c and the transmit leg
			 * carries the axial z. No extra z, no -initial_times —
			 * otherwise the scene and the beamformer agree on a
			 * law that is 50 % too deep at broadside. */
			double tau = (std::sqrt(dx * dx + z_m * z_m) +
				      z_m * std::cos(theta) +
				      x_m * std::sin(theta)) /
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
