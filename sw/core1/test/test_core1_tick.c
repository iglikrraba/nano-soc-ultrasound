/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * test_core1_tick.c - host unit test for the Core 1 monotonic time base.
 *
 * The defect this pins down (measured on silicon, 2026-11-25): the private
 * timer is a 1 ms down-counter, so a cross-tick difference underflows and
 * (t0 - t1) / 231 read back as 18,592,211 us for a 0.72 ms scan. `old_scan_us`
 * below is exactly that formula; it is kept so the defect is a number in a
 * test, not a paragraph in a journal.
 *
 * The replacement is the Cortex-A9 global timer: 64-bit, incrementing at
 * mpu_periph_clk, reset by nothing FreeRTOS does. `core1_gtimer_pair` is the
 * hi/lo/hi retry (pure, so it runs here), and `core1_ticks_to_us` must be
 * exact over a whole frame period, not just over one 1 ms reload.
 *
 * Build and run with `make -C sw/core1/test`.
 */
#include <stdio.h>

#include "core1_tick.h"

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

/* The pre-fix profiler: private timer, 32-bit down-counter, 1 ms reload. */
static uint32_t old_scan_us(uint32_t t0, uint32_t t1)
{
	return (t0 - t1) / (US_MPU_TIMER_HZ / 1000000u);
}

static void test_private_timer_alias_is_the_bug(void)
{
	uint32_t t0 = 64694u;
	uint32_t t1 = 231249u;		/* 166,555 counts later, one reload */
	uint32_t delta = t1 - t0;

	printf("== private-timer alias (the silicon defect)\n");

	/* 166,555 counts at 231.25 MHz is 720 us. The old formula reports a
	 * number 25,000x too large because bit 32 of the subtraction is not
	 * part of the counter. */
	CHECK_EQ(delta, 166555u);
	CHECK_EQ(core1_ticks_to_us(delta, US_GTIMER_HZ), 720u);
	CHECK_EQ(old_scan_us(t0, t1), 18592211u);

	/* And a 47 ms scan reads back identically to a 0.72 ms one: the counter
	 * is reloaded, so only the phase within the current millisecond
	 * survives, and 46 of the 47 ms are gone. */
	CHECK_EQ(old_scan_us(0u, 166555u), 18592211u);
	CHECK_EQ(old_scan_us(64694u, 231249u), old_scan_us(0u, 166555u));
	CHECK_EQ(core1_ticks_to_us(166555u + 46u * 231250u, US_GTIMER_HZ), 46720u);
	CHECK_EQ(166555u + 46u * 231250u, 10804055u);
}

static void test_ticks_to_us(void)
{
	printf("== ticks -> us\n");

	CHECK_EQ(core1_ticks_to_us(0u, US_GTIMER_HZ), 0u);
	CHECK_EQ(core1_ticks_to_us(231u, US_GTIMER_HZ), 1u);
	CHECK_EQ(core1_ticks_to_us(115u, US_GTIMER_HZ), 0u);	/* < 0.5 us */
	CHECK_EQ(core1_ticks_to_us(116u, US_GTIMER_HZ), 1u);	/* rounds */

	/* One frame period: 17,200 us = 3,977,500 ticks. */
	CHECK_EQ(core1_ticks_to_us(3977500ull, US_GTIMER_HZ), 17200ull);
	/* 47 ms, the interval the aliased measurement hid. */
	CHECK_EQ(core1_ticks_to_us(10868750ull, US_GTIMER_HZ), 47000ull);
	/* 100 s, well past any 32-bit count at 231.25 MHz. */
	CHECK_EQ(core1_ticks_to_us(23125000000ull, US_GTIMER_HZ), 100000000ull);

	/* No overflow in the intermediate product: the largest 32-bit delta
	 * is 4.29e9 ticks, i.e. 18.57 s. */
	CHECK_EQ(core1_ticks_to_us(0xFFFFFFFFull, US_GTIMER_HZ), 18572832ull);
}

static void test_prescaler(void)
{
	printf("== prescaler -> counter rate\n");

	/* Nothing on this board programs the prescaler, but the control field
	 * is readable and a nonzero value scales every duration. */
	CHECK_EQ(core1_gtimer_hz_for(0u), 231250000u);
	CHECK_EQ(core1_gtimer_hz_for(1u), 115625000u);
	CHECK_EQ(core1_gtimer_hz_for(3u), 57812500u);
	CHECK_EQ(core1_gtimer_hz_for(0xFFu), 903320u);

	/* 17,200 us at prescaler 1 is twice the ticks of prescaler 0. */
	CHECK_EQ(core1_ticks_to_us(3977500ull, core1_gtimer_hz_for(0u)), 17200ull);
	CHECK_EQ(core1_ticks_to_us(3977500ull, core1_gtimer_hz_for(1u)), 34400ull);
}

static void test_pair_retry(void)
{
	uint64_t v = 0u;

	printf("== 64-bit hi/lo/hi read\n");

	/* Stable high word: accepted. */
	CHECK_EQ(core1_gtimer_pair(0x00000001u, 0xFFFFFF00u, 0x00000001u, &v), 1);
	CHECK_EQ(v, 0x1FFFFFF00ull);

	/* High word moved between the two reads: retry, do not return a torn
	 * value (that is how a 64-bit read becomes a 1-in-2^32 glitch). */
	v = 0xDEADBEEFull;
	CHECK_EQ(core1_gtimer_pair(0x00000000u, 0xFFFFFFFFu, 0x00000001u, &v), 0);
	CHECK_EQ(v, 0xDEADBEEFull);

	/* Low word wrapped while the high word was stable. */
	CHECK_EQ(core1_gtimer_pair(0x12345678u, 0xFFFFFFFFu, 0x12345678u, &v), 1);
	CHECK_EQ(v, 0x12345678FFFFFFFFull);

	/* A 32-bit counter boundary is a 2-tick difference, not 2^32-2. */
	{
		uint64_t a, b;

		CHECK_EQ(core1_gtimer_pair(0x00000000u, 0xFFFFFFFEu,
					   0x00000000u, &a), 1);
		CHECK_EQ(core1_gtimer_pair(0x00000001u, 0x00000000u,
					   0x00000001u, &b), 1);
		CHECK_EQ(b - a, 2u);
	}
}

int main(void)
{
	printf("core1_tick host test\n");

	test_private_timer_alias_is_the_bug();
	test_ticks_to_us();
	test_prescaler();
	test_pair_retry();

	if (failures != 0) {
		printf("FAILED core1_tick: %d failure(s) in %d checks\n",
		       failures, checks);
		return 1;
	}

	printf("PASS core1_tick: %d checks, 64-bit monotonic time base\n", checks);
	return 0;
}
