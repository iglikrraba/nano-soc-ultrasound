/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * us_angle_q21.h - integer cos/sin for the fabric's Q2.21 steering registers.
 *
 * The fabric does not run a CORDIC. Core 0 (the platform driver) and Core 1
 * (bare metal) compute the Q2.21 coefficient pair and write ANGLE_COS_SIN[]
 * directly (ADR-0003 amendment, 2026-11-19). Kernel code may not use floating
 * point, and Core 1 has no libm, so the conversion is an integer CORDIC with no
 * division and no table lookup larger than 24 entries.
 *
 * Precision: the input is Q2.21 radians (1 LSB = 4.8e-7 rad), which is 5e-4
 * samples of transmit delay at 1,000 samples - 30x finer than the 1/64-sample
 * delay lattice. A Q1.15 angle (3.05e-5 rad) would be 0.03 sample, i.e. twice
 * the lattice, which is the defect this replaces.
 *
 * CORDIC rotation mode, 24 iterations, Q2.29 internal:
 *     x <- K, y <- 0, z <- theta
 *     repeat: sigma = sign(z); x -= sigma*(y>>i); y += sigma*(x>>i);
 *             z -= sigma*atan(2^-i)
 *     cos = x >> 8 (Q2.21), sin = y >> 8 (Q2.21)
 * K = 1/prod(cos(atan(2^-i))) = 0.6072529350, so starting at K cancels the
 * CORDIC gain (prod sqrt(1+4^-i) = 1.6467602581) and yields unit magnitude
 * without a final division.
 *
 * Usable range is |theta| < 99 deg; the steering bound is 21 deg, so no
 * quadrant reduction is needed (and none is done).
 */
#ifndef US_ANGLE_Q21_H
#define US_ANGLE_Q21_H

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#endif

/* |theta| <= 21.0 deg, the widest steering the 512-sample ring closes over. */
#define US_TX_THETA_DEG_MAX      21.0
#define US_TX_THETA_Q21_MAX      768646   /* round(21 deg * 2^21)               */
#define US_TX_THETA_Q15_MAX      12010    /* round(21 deg * 2^15), ANGLE_TABLE  */

#define US_ANGLE_Q21_SHIFT       21
#define US_ANGLE_Q21_ONE         (1 << US_ANGLE_Q21_SHIFT)

/*
 * Returns 0 and writes Q2.21 cos/sin, or -1 if the angle is outside the
 * supported range (the caller must reject it, not clamp it: a silently
 * clamped angle is a wrong image).
 */
static inline int us_angle_sincos_q21(int32_t theta_q21,
                                      int32_t *cos_q21, int32_t *sin_q21)
{
	/* atan(2^-i) in Q2.29 */
	static const int32_t atan_q29[24] = {
		421657428, 248918915, 131521918, 66762579,
		33510843,  16771758,  8387925,   4194219,
		2097141,   1048575,   524288,    262144,
		131072,    65536,     32768,     16384,
		8192,      4096,      2048,      1024,
		512,       256,       128,        64,
	};
	/* 1/A where A = prod sqrt(1 + 4^-i) = 1.6467602581, in Q2.29 */
	const int32_t k_q29 = 326016437;
	int64_t x = k_q29;
	int64_t y = 0;
	int64_t z;
	int i;

	if (theta_q21 > US_TX_THETA_Q21_MAX || theta_q21 < -US_TX_THETA_Q21_MAX)
		return -1;

	/* Q2.21 radians -> Q2.29 radians: a left shift of 8, no multiply. */
	z = (int64_t)theta_q21 << 8;

	for (i = 0; i < 24; i++) {
		int64_t x_old = x;
		int64_t y_old = y;

		if (z >= 0) {
			x = x_old - (y_old >> i);
			y = y_old + (x_old >> i);
			z -= atan_q29[i];
		} else {
			x = x_old + (y_old >> i);
			y = y_old - (x_old >> i);
			z += atan_q29[i];
		}
	}

	/* Q2.29 -> Q2.21, round half toward +infinity like every other stage. */
	*cos_q21 = (int32_t)((x + (1 << 7)) >> 8);
	*sin_q21 = (int32_t)((y + (1 << 7)) >> 8);
	return 0;
}

#endif /* US_ANGLE_Q21_H */
