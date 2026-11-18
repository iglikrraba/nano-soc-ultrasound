/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_tick.c - Cortex-A9 private timer as the FreeRTOS tick.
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

uint32_t core1_tick_counter(void)
{
	return mmio_r32(s_timer_base + US_MPU_TIMER_COUNTER);
}
