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
 * The private timer counts at the MPCore peripheral clock, not the MPU core
 * clock. Measured on the DE0-Nano-SoC at bring-up (`clk_summary`):
 *
 *     mpuclk         = 925,000,000 Hz
 *     mpu_periph_clk = 231,250,000 Hz   (mpuclk / 4, timer@fffec600)
 *
 * The old 800/400 MHz pair was the nominal Altera SDRAM-controller PLL
 * frequency, not the clock the A9 MPCore actually runs from. Using it made
 * every microsecond measurement (tick reload, scan_us, frame jitter) 15.6 %
 * short. These are the measured values.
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

/* Measured `mpuclk`; FreeRTOS scheduling constant and nothing else. */
#define US_CORE1_CPU_HZ         925000000u

/* Measured `mpu_periph_clk`, the Cortex-A9 MPCore peripheral clock that
 * drives timer@fffec600 (private timer, global timer) and the GIC. It is
 * mpuclk / 4, not / 2. This is the frequency of `core1_tick_counter()` and
 * therefore of every microsecond jitter/scan measurement. */
#define US_CORE1_PERIPH_HZ      231250000u
#define US_MPU_TIMER_HZ         US_CORE1_PERIPH_HZ

void core1_tick_init(uintptr_t timer_base, uint32_t timer_hz, uint32_t tick_hz);

/* Called from the FreeRTOS port via configSETUP_TICK_INTERRUPT(). */
void core1_tick_start(void);

/* Called from FreeRTOS_Tick_Handler() via configCLEAR_TICK_INTERRUPT(). */
void core1_tick_clear(void);

/* Free-running counter, for per-frame profiling. Wraps; take deltas. */
uint32_t core1_tick_counter(void);

#endif /* CORE1_TICK_H */
