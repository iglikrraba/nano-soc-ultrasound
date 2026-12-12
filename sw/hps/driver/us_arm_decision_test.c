/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * us_arm_decision_test.c - host test for the ADR-0004 torn-bank rules.
 *
 * The critical regression: START arms fabric frame 0 / bank 0, ingest frame
 * 1 queues bank 1, and then ingest frame 2 (same parity as the in-flight
 * bank 0) arrives. Idempotency must compare the caller's sequence, so frame 2
 * is TORN, not a silent retry of frame 0.
 */
#include <stdio.h>
#include <string.h>

#include "us_arm_decision.h"
#include "us_frame_seq.h"

static int failures;
static int checks;

#define CHECK(cond)                                                          \
	do {                                                                 \
		checks++;                                                    \
		if (!(cond)) {                                               \
			failures++;                                          \
			fprintf(stderr, "%s:%d: CHECK failed: %s\n",         \
				__FILE__, __LINE__, #cond);                  \
		}                                                            \
	} while (0)

#define CHECK_EQ(a, b)                                                       \
	do {                                                                 \
		checks++;                                                    \
		if ((a) != (b)) {                                            \
			failures++;                                          \
			fprintf(stderr, "%s:%d: CHECK_EQ failed: %s == %s\n", \
				__FILE__, __LINE__, #a, #b);                 \
		}                                                            \
	} while (0)

static struct us_arm_state base_state(void)
{
	struct us_arm_state st;

	memset(&st, 0, sizeof(st));
	st.started = true;
	st.fabric_seq = 0;	/* START armed fabric frame 0, bank 0 */
	st.idle = false;	/* the calibration frame is in flight */
	st.have_last_arm = true;
	st.last_arm_seq = 0;	/* arm_at_start names the fabric frame */
	st.last_arm_bank = 0;
	return st;
}

int main(void)
{
	struct us_arm_state st;

	/* 1. The START calibration retry is idempotent. */
	st = base_state();
	CHECK(us_arm_decide(&(struct us_arm_request){0, 0, 1}, &st) ==
	      US_ARM_RETRY);

	/* 1b. START at fabric_seq 1 with a sender that also starts at 1.
	 * The one-time START handshake is a separate namespace from the
	 * caller's ingest sequence: after arm_at_start() consumes it, an
	 * ingest frame 1 is the bank the calibration frame is still reading
	 * (TORN), not a second retry. */
	st = base_state();
	st.fabric_seq = 1;
	st.idle = false;
	st.have_last_arm = false;
	st.last_arm_seq = 0;
	st.last_arm_bank = 0;
	st.start_retry_armed = true;
	st.start_retry_seq = 1;
	st.start_retry_bank = 1;
	CHECK(us_arm_decide(&(struct us_arm_request){1, 1, 0}, &st) ==
	      US_ARM_START_RETRY);
	st.start_retry_armed = false;	/* consumed by arm_at_start() */
	CHECK(us_arm_decide(&(struct us_arm_request){1, 1, 0}, &st) ==
	      US_ARM_TORN);

	/* 2. Frame 1 queues the next bank while frame 0 is in flight. */
	st = base_state();
	CHECK(us_arm_decide(&(struct us_arm_request){1, 1, 0}, &st) ==
	      US_ARM_QUEUE);
	st.arm_pending = true;
	st.pending_seq = 1;
	st.pending_bank = 1;

	/* 3. A retry of the queued frame is idempotent. */
	CHECK(us_arm_decide(&(struct us_arm_request){1, 1, 0}, &st) ==
	      US_ARM_RETRY);

	/* 4. Frame 2 aliases bank 0, the bank the fabric is reading. It must
	 * be TORN, not a retry of frame 0 / not a replacement of frame 1. */
	CHECK(us_arm_decide(&(struct us_arm_request){2, 0, 1}, &st) ==
	      US_ARM_TORN);

	/* 5. Frame 3 aliases bank 1, the queued bank. Ingest has overwritten
	 * the queued frame's data, so it must also be TORN (never silently
	 * replace the queue). */
	CHECK(us_arm_decide(&(struct us_arm_request){3, 1, 0}, &st) ==
	      US_ARM_TORN);

	/* 6. Without a pending arm, the next bank is accepted. */
	st.arm_pending = false;
	CHECK(us_arm_decide(&(struct us_arm_request){1, 1, 0}, &st) ==
	      US_ARM_QUEUE);

	/* 7. Idle parity: same bank arms, opposite bank skips. */
	st = base_state();
	st.idle = true;
	CHECK(us_arm_decide(&(struct us_arm_request){0, 0, 1}, &st) ==
	      US_ARM_RETRY);	/* same frame already armed */
	CHECK(us_arm_decide(&(struct us_arm_request){1, 1, 0}, &st) ==
	      US_ARM_SKIP);
	CHECK(us_arm_decide(&(struct us_arm_request){2, 0, 1}, &st) ==
	      US_ARM_ARM_NOW);

	/* 8. Malformed requests and an unstarted device. */
	st = base_state();
	CHECK(us_arm_decide(&(struct us_arm_request){1, 0, 0}, &st) ==
	      US_ARM_INVALID);
	CHECK(us_arm_decide(&(struct us_arm_request){1, 0, 1}, &st) ==
	      US_ARM_INVALID);
	st.started = false;
	CHECK(us_arm_decide(&(struct us_arm_request){0, 0, 1}, &st) ==
	      US_ARM_INVALID);

	/* 9. FRAME_SEQ wrap 0xFFFF -> 0. The next frame after 0xFFFF reads
	 * bank 0, not bank 1; the decision must use the incremented value,
	 * not a wider comparison that pins at 0x10000. */
	st = base_state();
	st.fabric_seq = 0xFFFFu;
	st.idle = false;
	st.have_last_arm = false;
	CHECK(us_arm_decide(&(struct us_arm_request){1, 1, 0}, &st) ==
	      US_ARM_TORN);	/* bank 1 is the bank being read */
	CHECK(us_arm_decide(&(struct us_arm_request){2, 0, 1}, &st) ==
	      US_ARM_QUEUE);	/* bank 0 is the next frame */
	st.idle = true;
	CHECK(us_arm_decide(&(struct us_arm_request){1, 1, 0}, &st) ==
	      US_ARM_ARM_NOW);	/* current frame reads bank 1 */
	CHECK(us_arm_decide(&(struct us_arm_request){2, 0, 1}, &st) ==
	      US_ARM_SKIP);	/* opposite bank waits */
	/* After the wrap the idle frame is seq 0 / bank 0. */
	st.fabric_seq = 0;
	CHECK(us_arm_decide(&(struct us_arm_request){2, 0, 1}, &st) ==
	      US_ARM_ARM_NOW);

	/* 10. Overrun detection uses the 16-bit serial distance, not a raw
	 * `>`. 65535 -> 1 is a forward step of two (one frame skipped); a raw
	 * compare sees 1 > 65536 as false and silently forgets the overrun. */
	CHECK_EQ(us_seq16_overrun(5, 4), 0u);		/* adjacent completions */
	CHECK_EQ(us_seq16_overrun(7, 4), 2u);		/* two frames skipped */
	CHECK_EQ(us_seq16_overrun(1, 0xFFFFu), 1u);	/* across the wrap */
	CHECK_EQ(us_seq16_overrun(3, 0xFFFDu), 5u);	/* wrap plus four */
	CHECK_EQ(us_seq16_overrun(4, 6), 0u);		/* backwards: no overrun */
	CHECK_EQ(us_seq16_delta(0, 0xFFFFu), 1);	/* 65535 -> 0 is +1 */

	if (failures != 0) {
		printf("FAIL us_arm_decision: %d failure(s) in %d checks\n",
		       failures, checks);
		return 1;
	}
	printf("PASS us_arm_decision: %d checks (torn-bank collision refused)\n",
	       checks);
	return 0;
}
