/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_tick.c - Cortex-A9 private timer as the FreeRTOS tick, global timer as
 *                the monotonic time base.
 *
 * See core1_tick.h for why the two are different registers: the private timer
 * reloads every 1 ms and its 32-bit counter therefore aliases every 1 ms,
 * which silently dropped whole milliseconds out of every profile measurement.
 */
#include "core1_tick.h"

static inline void mmio_w32(uintptr_t addr, uint32_t val)
{
	*(volatile uint32_t *)addr = val;
}

static inline uint32_t mmio_r32(uintptr_t addr)
{
	return *(volatile uint32_t *)addr;
}

static uintptr_t s_timer_base = US_MPU_TIMER_BASE;
static uint32_t s_gt_hz = US_CORE1_PERIPH_HZ;
static uint32_t s_timer_hz = US_MPU_TIMER_HZ;
static uint32_t s_tick_hz = 1000u;

void core1_tick_init(uintptr_t timer_base, uint32_t timer_hz, uint32_t tick_hz)
{
	s_timer_base = timer_base;
	s_timer_hz = timer_hz ? timer_hz : US_MPU_TIMER_HZ;
	s_tick_hz = tick_hz ? tick_hz : 1000u;
}

void core1_tick_start(void)
{
	uint32_t reload = s_timer_hz / s_tick_hz;

	if (reload == 0u)
		reload = 1u;

	/* Stop and clear before reprogramming, so a restart after
	 * vTaskStartScheduler() does not carry a stale pending IRQ. */
	mmio_w32(s_timer_base + US_MPU_TIMER_CONTROL, 0u);
	mmio_w32(s_timer_base + US_MPU_TIMER_ISR, 1u);
	mmio_w32(s_timer_base + US_MPU_TIMER_LOAD, reload - 1u);
	mmio_w32(s_timer_base + US_MPU_TIMER_CONTROL,
		 US_MPU_TIMER_ENABLE | US_MPU_TIMER_AUTORELOAD |
			 US_MPU_TIMER_IRQ_EN);
}

void core1_tick_clear(void)
{
	mmio_w32(s_timer_base + US_MPU_TIMER_ISR, 1u);
}

/* ------------------------------------------------------------------------- */
/* 64-bit monotonic time base (A9 global timer)                              */
/* ------------------------------------------------------------------------- */

uint32_t core1_gtimer_hz_for(uint32_t prescaler)
{
	uint32_t div = (prescaler & 0xFFu) + 1u;

	return US_CORE1_PERIPH_HZ / div;
}

int core1_gtimer_pair(uint32_t hi, uint32_t lo, uint32_t hi2, uint64_t *out)
{
	if (hi != hi2)
		return 0;
	if (out != 0)
		*out = ((uint64_t)hi << 32) | (uint64_t)lo;
	return 1;
}

uint64_t core1_ticks_to_us(uint64_t ticks, uint32_t hz)
{
	uint64_t whole;
	uint64_t rem;

	if (hz == 0u)
		return 0u;
	/* Split the division so ticks * 1000000 cannot overflow: only the
	 * sub-second remainder is scaled, and it is < hz. */
	whole = ticks / hz;
	rem = ticks - whole * hz;
	return whole * 1000000u + (rem * 1000000u + hz / 2u) / hz;
}

uint64_t core1_gtimer_ticks(void)
{
	uint32_t hi;
	uint32_t lo;
	uint32_t hi2;
	uint64_t v;

	/* Bounded retry: the high word only moves when the low word wraps
	 * (every 18.6 s at 231.25 MHz), so one retry is already generous. */
	do {
		hi = mmio_r32(US_GTIMER_BASE + US_GTIMER_COUNTER_HI);
		lo = mmio_r32(US_GTIMER_BASE + US_GTIMER_COUNTER_LO);
		hi2 = mmio_r32(US_GTIMER_BASE + US_GTIMER_COUNTER_HI);
	} while (core1_gtimer_pair(hi, lo, hi2, &v) == 0);

	return v;
}

int core1_gtimer_start(void)
{
	uint32_t ctrl = mmio_r32(US_GTIMER_BASE + US_GTIMER_CONTROL);
	uint64_t t0 = 0u;
	uint64_t t1 = 0u;
	uint32_t spins = 0u;

	if ((ctrl & US_GTIMER_ENABLE) == 0u) {
		mmio_w32(US_GTIMER_BASE + US_GTIMER_CONTROL,
			 ctrl | US_GTIMER_ENABLE);
		ctrl = mmio_r32(US_GTIMER_BASE + US_GTIMER_CONTROL);
	}

	/* The counter divides mpu_periph_clk by (prescaler + 1). Nothing on
	 * this board sets it, but reading it costs one MMIO load and a wrong
	 * time base is exactly the class of bug this module exists to end. */
	s_gt_hz = core1_gtimer_hz_for((ctrl >> 8) & 0xFFu);

	/* The counter is the only time base the tracker has: prove it moves
	 * before anything is timed with it, rather than publishing zeros that
	 * look like a fast scan. 100,000 reads at a few cycles each is well
	 * under a millisecond of real time. */
	t0 = core1_gtimer_ticks();
	do {
		t1 = core1_gtimer_ticks();
	} while (t1 == t0 && ++spins < 100000u);

	return t1 == t0 ? -1 : 0;
}

uint32_t core1_gtimer_hz(void)
{
	return s_gt_hz;
}

uint64_t core1_gtimer_us(void)
{
	return core1_ticks_to_us(core1_gtimer_ticks(), s_gt_hz);
}
