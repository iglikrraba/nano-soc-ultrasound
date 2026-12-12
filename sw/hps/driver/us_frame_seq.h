/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * us_frame_seq.h - serial arithmetic for the 16-bit fabric FRAME_SEQ.
 *
 * FRAME_SEQ counts completed frames in 16 bits and wraps 65535 -> 0. The
 * driver's overrun detector compares the new counter with the last published
 * one, so a raw `>` reports the whole 65535-frame range as an overrun on the
 * wrap clock, and a raw `<` would report a wrap as a backwards jump. Both
 * tests use the signed 16-bit distance, the same form the daemon uses for its
 * restart window.
 *
 * Pure and header-only so the host test can exercise the wrap without a
 * kernel or a board.
 */
#ifndef US_FRAME_SEQ_H
#define US_FRAME_SEQ_H

#ifdef __KERNEL__
#include <linux/types.h>
typedef u32 us_seq_u32;
typedef u16 us_seq_u16;
typedef s16 us_seq_s16;
#else
#include <stdint.h>
typedef uint32_t us_seq_u32;
typedef uint16_t us_seq_u16;
typedef int16_t us_seq_s16;
#endif

/* Signed distance `to` - `from` on the 16-bit circle. */
static inline us_seq_s16 us_seq16_delta(us_seq_u32 to, us_seq_u32 from)
{
	return (us_seq_s16)(us_seq_u16)(to - from);
}

/*
 * Frames completed between the published counter `from` and the new `to`,
 * excluding the new frame itself: 0 when they are adjacent (the normal case),
 * n when n frames were skipped by a slow consumer. Negative distances count
 * as 0 (a stale read is not an overrun).
 */
static inline us_seq_u32 us_seq16_overrun(us_seq_u32 to, us_seq_u32 from)
{
	us_seq_s16 delta = us_seq16_delta(to, from);

	return delta > 1 ? (us_seq_u32)delta - 1u : 0u;
}

#endif /* US_FRAME_SEQ_H */
