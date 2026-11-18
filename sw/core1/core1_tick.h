/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_tick.h - Cortex-A9 private timer as the FreeRTOS tick source.
 *
 * The Cyclone V HPS has no "OS timer" of its own; the A9 MPCore per-CPU
 * private timer is the architectural tick source and its interrupt is PPI 29
 * in the ARM Cortex-A9 MPCore TRM. PPI configuration is banked per CPU
 * interface, so Core 1 arming it cannot disturb Core 0, and Core 0's own use of
 * its private timer is completely independent.
 *
 * The private timer counts at the MPCore peripheral clock. On Cyclone V that is
 * the MPU clock divided by two, which is why US_MPU_TIMER_HZ is not
 * configCPU_CLOCK_HZ. VERIFY at bring-up: read the boot log's CPU frequency
 * and check a 1 s tick count against the global timer before trusting frame
 * timing measurements.
 */
#ifndef CORE1_TICK_H
#define CORE1_TICK_H

#include <stdint.h>

#define US_MPU_TIMER_BASE       0xFFFEC600u
#define US_MPU_TIMER_LOAD       0x00u
#define US_MPU_TIMER_COUNTER    0x04u
#define US_MPU_TIMER_CONTROL    0x08u
#define US_MPU_TIMER_ISR        0x0Cu

#define US_MPU_TIMER_ENABLE     (1u << 0)
#define US_MPU_TIMER_AUTORELOAD (1u << 1)
#define US_MPU_TIMER_IRQ_EN     (1u << 2)
#define US_MPU_TIMER_PRESCALER  (1u << 8)   /* divide by 256, 0 = divide by 1 */

/* A9 MPCore peripheral clock = MPU clock / 2. */
#define US_CORE1_CPU_HZ         800000000u
#define US_MPU_TIMER_HZ         (US_CORE1_CPU_HZ / 2u)

void core1_tick_init(uintptr_t timer_base, uint32_t timer_hz, uint32_t tick_hz);

/* Called from the FreeRTOS port via configSETUP_TICK_INTERRUPT(). */
void core1_tick_start(void);

/* Called from FreeRTOS_Tick_Handler() via configCLEAR_TICK_INTERRUPT(). */
void core1_tick_clear(void);

/* Free-running counter, for per-frame profiling. Wraps; take deltas. */
uint32_t core1_tick_counter(void);

#endif /* CORE1_TICK_H */
