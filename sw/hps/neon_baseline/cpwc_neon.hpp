// SPDX-License-Identifier: GPL-2.0-only
/*
 * cpwc_neon.hpp - CPU reference for the CPWC datapath (see cpwc_neon.cpp).
 *
 * Geometry and formats are the locked ones: 256 x 768 output, 128 elements,
 * 1792 samples per channel (the fabric slice, ADR-0002 amendment), N_pw in
 * {1,3,5}, int32 Q26.6 per angle and Q28.4 compounded. Nothing here is tunable
 * at run time that ADR-0002 does not make a CSR field.
 *
 * The delay arithmetic is integer and mirrors host/ref_fixed.py exactly:
 * x in Q9.6, z in UQ10.6 (1/64 RF sample), cos/sin in Q2.21, sample index in
 * UQ12.6. Only the geometry -> lattice rounding touches a float, once.
 */
#ifndef CPWC_NEON_HPP
#define CPWC_NEON_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

namespace us {

class CpwcBaseline {
public:
	static constexpr int kLateral = 256;
	static constexpr int kDepth = 768;
	static constexpr int kElements = 128;
	static constexpr int kSamples = 1792;
	static constexpr int kMaxAngles = 5;

	/* tue-carotid / L11-5v (docs/ARCHITECTURE.md). */
	static constexpr double kFs = 31.25e6;
	static constexpr double kFc = 7.8125e6;		/* fs / 4 */
	static constexpr double kC = 1540.0;
	static constexpr double kPitch = 0.3e-3;	/* L11-5v element pitch */
	static constexpr double kZ0 = 5.0e-3;		/* ROI start, metres     */
	static constexpr double kZ1 = 35.0e-3;		/* ROI end, metres       */

	/* Q formats. */
	static constexpr int kPerAngleFrac = 6;		/* Q26.6               */
	static constexpr int kCompoundedFrac = 4;	/* Q28.4               */
	static constexpr int kRadixStep = kPerAngleFrac - kCompoundedFrac;

	struct Delay {
		int32_t index;		/* integer sample index, UQ12.6 >> 6   */
		int16_t frac_q6;	/* UQ0.6 fraction, 0..63 (1/64 lattice) */
		int16_t apod_q15;	/* Q1.15 apodisation                   */
	};

	explicit CpwcBaseline(int n_pw, double f_number = 1.5);

	bool valid() const { return valid_; }
	int n_pw() const { return n_pw_; }

	void set_theta(int idx, double theta_rad);

	/* Raw RF for one angle: 1792 x 128 int16, sample-major (n_el
	 * contiguous), exactly the layout the F2S_0 read and the UDP ingest
	 * produce. */
	int16_t *rf(int idx);
	const int16_t *rf(int idx) const;

	/* One angle -> 256 x 768 int32 Q26.6. */
	void beamform_angle(int idx, int32_t *out_q26_6) const;

	/* All N_pw angles -> 256 x 768 int32 Q28.4. `last_q26_6`, if given,
	 * receives the final angle's accumulator (what the Hilbert stage
	 * consumes in the fabric). */
	void beamform(int32_t *compound_q28_4, int32_t *last_q26_6 = nullptr) const;

	/* Exposed for tests: the delay and apodisation of one (pixel, channel)
	 * pair at angle 0. */
	Delay delay_for(int lateral, int depth, int element) const;
	Delay delay_for_angle(int lateral, int depth, int element,
			      double theta) const;

	static double z_for_depth(int depth);
	static double x_for_lateral(int lateral);
	static double x_for_element(int element);

private:
	int n_pw_;
	double f_number_;
	bool valid_ = true;
	std::vector<int16_t> rf_;	/* 5 x 1792 x 128 */
	std::vector<double> theta_;	/* radians, per angle */
};

/* Synthesise RF for a single point scatterer at (x_m, z_m), on every angle of
 * the baseline. Used by the tests and the CLI; a linear system, so a point in
 * must be a point out. */
void synthesize_point_target(CpwcBaseline &bf, double x_m, double z_m,
			     double amplitude = 12000.0);

}  // namespace us

#endif	// CPWC_NEON_HPP
