/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_tick.h - Cortex-A9 private timer (FreeRTOS tick) and global timer
 *                (monotonic time base).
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
 *
 * ---------------------------------------------------------------------------
 * Why the private timer is NOT the time base
 * ---------------------------------------------------------------------------
 * `core1_tick_init(..., configTICK_RATE_HZ)` programs the private timer with a
 * 1 ms autoreload, so its COUNTER register is a 32-bit *down*-counter that
 * wraps every 231,250 counts. Two reads more than 1 ms apart alias: the
 * subtraction also wraps bit 32, and the elapsed *milliseconds* disappear.
 * On silicon that turned a 0.72 ms ROI scan into `scan_us = 18,592,211`
 * (the whole 2^32 modulus divided by 231) and a ~47 ms frame interval into
 * `cycles_last = 0xFFFF223C`, i.e. it hid the very number that explained the
 * missed frames. No arithmetic on the private timer can recover it.
 *
 * The monotonic time base is therefore the A9 **global timer**: a 64-bit
 * incrementing counter, clocked by mpu_periph_clk, in the MPCore private
 * region. Cyclone V TRM 9 "Cortex-A9 Microprocessor Unit Subsystem":
 *
 *   - Table 10-16, p.10-72 (pdf 739): Global Timer registers
 *     0xFFFEC200..0xFFFEC2FF (the table's start column reads 0xFFFC200; the
 *     module range at the top of the page is 0xFFFEC000..0xFFFEEFFF).
 *   - "Global Timer", p.10-25/26 (pdf 692/693): 64-bit incrementing counter,
 *     "Clocked by mpu_periph_clk, running at 1/4 the rate of mpu_clk".
 *
 * The register offsets and the control-register bit meanings are from the
 * ARM Cortex-A9 MPCore TRM ("Global timer, Private timers, and Watchdog
 * registers"), which is not part of this repository's datasheet corpus; the
 * Cyclone V TRM only gives the base address and the clock. The layout used
 * here is Counter Low +0x00, Counter High +0x04, Control +0x08, enable bit 0.
 * It is verified on the board, not assumed: `core1_gtimer_start()` refuses to
 * return until two reads differ (`halt_reason = CORE1_HALT_ASSERT` otherwise),
 * c1_peek dumps the counter twice, and every published timestamp is checked
 * against the frame period it must reproduce.
 *
 * The global timer is shared by both cores. Linux on this board does not use
 * it (CONFIG_ARM_GLOBAL_TIMER is not set and the SocFPGA clockevents are the
 * dw_apb timers), so Core 1 writes only the enable bit, and only if it is
 * clear.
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

/* Global timer, TRM 9 Table 10-16 p.10-72. */
#define US_GTIMER_BASE          0xFFFEC200u
#define US_GTIMER_COUNTER_LO    0x00u
#define US_GTIMER_COUNTER_HI    0x04u
#define US_GTIMER_CONTROL       0x08u
#define US_GTIMER_ENABLE        (1u << 0)

/* Measured `mpuclk`; FreeRTOS scheduling constant and nothing else. */
#define US_CORE1_CPU_HZ         925000000u

/* Measured `mpu_periph_clk`, the Cortex-A9 MPCore peripheral clock that
 * drives timer@fffec600 (private timer, global timer) and the GIC. It is
 * mpuclk / 4, not / 2. This is the frequency of the private timer, of the
 * global timer, and therefore of every microsecond jitter/scan measurement. */
#define US_CORE1_PERIPH_HZ      231250000u
#define US_MPU_TIMER_HZ         US_CORE1_PERIPH_HZ
#define US_GTIMER_HZ            US_CORE1_PERIPH_HZ

void core1_tick_init(uintptr_t timer_base, uint32_t timer_hz, uint32_t tick_hz);

/* Called from the FreeRTOS port via configSETUP_TICK_INTERRUPT(). */
void core1_tick_start(void);

/* Called from FreeRTOS_Tick_Handler() via configCLEAR_TICK_INTERRUPT(). */
void core1_tick_clear(void);

/*
 * Start the 64-bit monotonic time base on the global timer. Idempotent; sets
 * the enable bit only if the counter is stopped, then verifies that it is
 * actually counting. Call once from core1_main() before anything is timed.
 * Returns 0 when the counter moved, -1 when it did not (the caller turns that
 * into CORE1_HALT_ASSERT rather than publishing zeros).
 */
int core1_gtimer_start(void);

/* 64-bit monotonic count of global-timer clocks since the timer started. */
uint64_t core1_gtimer_ticks(void);

/* The counter's actual rate: US_CORE1_PERIPH_HZ / (prescaler + 1), latched by
 * core1_gtimer_start() from the control register. Every ticks -> us conversion
 * must use this, not US_GTIMER_HZ, or a prescaler silently scales every
 * duration. */
uint32_t core1_gtimer_hz(void);

/* Pure: prescaler field (control bits 15:8) -> counter rate. */
uint32_t core1_gtimer_hz_for(uint32_t prescaler);

/* Whole microseconds since the timer started. */
uint64_t core1_gtimer_us(void);

/*
 * Pure helpers. These are the host-testable half: no MMIO, no system
 * registers, no clock.
 */

/*
 * Assemble a 64-bit read from its three halves: high, low, high-again. Returns
 * 1 and stores the value when the high word was stable (the low word may have
 * wrapped into it), 0 when the caller must retry. A plain hi;lo pair can tear
 * exactly once per 2^32 ticks, which at 231.25 MHz is every 18.6 s; with a
 * 1 ms-aliased 32-bit counter the same bug fired 1000 times a second.
 */
int core1_gtimer_pair(uint32_t hi, uint32_t lo, uint32_t hi2, uint64_t *out);

/*
 * ticks -> whole microseconds, rounded to nearest, exact for every 64-bit
 * input (no ticks * 1000000 overflow): the quotient is taken out first.
 */
uint64_t core1_ticks_to_us(uint64_t ticks, uint32_t hz);

#endif /* CORE1_TICK_H */
