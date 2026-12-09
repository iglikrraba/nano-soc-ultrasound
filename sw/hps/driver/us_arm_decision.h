/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * us_arm_decision.h - pure ADR-0004 ARM decision, with no kernel dependencies.
 *
 * The driver's ioctl path and the host test share this function so the
 * torn-bank rules are exercised without a board. The wire sequence
 * (`req.frame_seq`, the sender's stream frame) and the fabric's `FRAME_SEQ`
 * are independent counters: idempotency compares the caller's sequence,
 * never the fabric's.
 */
#ifndef US_ARM_DECISION_H
#define US_ARM_DECISION_H

#ifdef __KERNEL__
#include <linux/types.h>
typedef u32 us_arm_u32;
typedef bool us_arm_bool;
#else
#include <stdbool.h>
#include <stdint.h>
typedef uint32_t us_arm_u32;
typedef bool us_arm_bool;
#endif

enum us_arm_decision {
	US_ARM_INVALID = -1,	/* malformed request / not started        */
	US_ARM_ARM_NOW = 0,	/* idle: arm FRAME_SEQ on this bank        */
	US_ARM_SKIP = 1,	/* idle: completed frame is one ahead      */
	US_ARM_QUEUE = 2,	/* busy: queue for the next FRAME_DONE     */
	US_ARM_RETRY = 3,	/* exact caller frame already armed/queued */
	US_ARM_TORN = 4,	/* busy and the bank is being read/written */
	US_ARM_START_RETRY = 5,	/* one-time START calibration handshake   */
};

struct us_arm_request {
	us_arm_u32 frame_seq;	/* sender's stream frame s                  */
	us_arm_u32 bank;	/* s & 1                                    */
	us_arm_u32 write_bank;	/* (s + 1) & 1                              */
};

struct us_arm_state {
	us_arm_bool started;
	us_arm_bool idle;		/* STATUS.IDLE                      */
	us_arm_bool have_last_arm;
	us_arm_bool arm_pending;
	us_arm_bool start_retry_armed;	/* START handshake still pending */
	us_arm_u32 last_arm_seq;	/* caller's frame_seq of the last arm */
	us_arm_u32 last_arm_bank;
	us_arm_u32 pending_seq;		/* caller's frame_seq of the queued arm */
	us_arm_u32 pending_bank;
	us_arm_u32 start_retry_seq;	/* caller seq named at START        */
	us_arm_u32 start_retry_bank;
	us_arm_u32 fabric_seq;		/* US_CSR_FRAME_SEQ                 */
};

static inline us_arm_u32 us_arm_bank_of(us_arm_u32 seq)
{
	return seq & 1u;
}

static inline enum us_arm_decision
us_arm_decide(const struct us_arm_request *req, const struct us_arm_state *st)
{
	if (!st->started)
		return US_ARM_INVALID;
	if (req->bank != (req->frame_seq & 1u))
		return US_ARM_INVALID;
	if (req->write_bank != ((req->frame_seq + 1u) & 1u) ||
	    req->bank == req->write_bank)
		return US_ARM_INVALID;

	/* The one-time START calibration handshake. It is a separate
	 * namespace from the caller's ingest sequence: the driver sets
	 * `start_retry_*` from the fabric's FRAME_SEQ at START and consumes
	 * this flag on exactly one arm_at_start() call. A sender that happens
	 * to use the same number for its first ingest frame must not match
	 * this after the handshake (that would hide a torn bank). */
	if (st->start_retry_armed &&
	    st->start_retry_seq == req->frame_seq &&
	    st->start_retry_bank == req->bank)
		return US_ARM_START_RETRY;

	/* A retry of the exact frame the driver last armed, or the exact frame
	 * already queued. This is the only idempotent case: a *later* ingest
	 * frame can alias the same bank parity, and must not be mistaken for a
	 * retry (that is the torn-bank regression). */
	if (st->have_last_arm && st->last_arm_seq == req->frame_seq &&
	    st->last_arm_bank == req->bank)
		return US_ARM_RETRY;
	if (st->arm_pending && st->pending_seq == req->frame_seq &&
	    st->pending_bank == req->bank)
		return US_ARM_RETRY;

	if (st->idle) {
		if (req->bank != us_arm_bank_of(st->fabric_seq))
			return US_ARM_SKIP;
		return US_ARM_ARM_NOW;
	}

	/* Busy. One ARM is already queued for the next bank. A different
	 * frame cannot be accepted: it is either the bank the fabric is
	 * reading now, or the queued bank that ingest has overwritten under
	 * us. Silently replacing the queued request would arm a torn bank. */
	if (st->arm_pending)
		return US_ARM_TORN;

	if (req->bank == us_arm_bank_of(st->fabric_seq + 1u))
		return US_ARM_QUEUE;
	return US_ARM_TORN;
}

#endif /* US_ARM_DECISION_H */
