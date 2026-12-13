/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_main.c - Core 1 application skeleton (FreeRTOS, AMP with Linux).
 *
 * Scope of this file: boot the scheduler, own GIC 72, and prove the interrupt
 * path works end to end. The physiological-tracking algorithm that will run
 * here is deliberately not implemented yet - the fabric that produces frames
 * does not exist, and the placement decision (Core 1 vs fabric) is still open
 * (ADR-0002, "Still open"). What is here is the part that is already locked:
 * the OCRAM budget, the interrupt contract, the shared DDR3 block, and the
 * rule that Core 1 never touches the GIC distributor enable.
 *
 * Memory: everything below runs out of 64 KiB of OCRAM. Static allocation only
 * (configSUPPORT_DYNAMIC_ALLOCATION = 0), so the RSS is a link-time number the
 * linker script can assert on, not a runtime surprise.
 */
#include <stdint.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "core1_boot.h"
#include "core1_gic.h"
#include "core1_tick.h"
#include "mmu_core1.h"
#include "us_csr_map.h"
#include "us_display_proto.h"
#include "wall_tracker.h"

/* Core 1's view of the fabric CSR block (HPS-to-FPGA lightweight aperture). */
#define CORE1_CSR_BASE          ((uintptr_t)US_CSR_PHYS_BASE)

/* Shared telemetry block, Non-Cacheable reserved DDR3. */
#define CORE1_SHARED            ((volatile struct core1_shared *)CORE1_SHARED_BLOCK_ADDR)

/* Tracker telemetry and ROI mailbox live in the same 4 KiB block, past the
 * frozen struct core1_shared (core1_boot.h). The offsets are part of
 * us_display_proto.h so Core 0 reads the same layout. */
#define CORE1_TELEMETRY \
	((volatile struct us_tracker_telemetry *)(uintptr_t) \
	 (CORE1_SHARED_BLOCK_ADDR + US_TRACKER_SHARED_OFFSET))
#define CORE1_CTRL \
	((volatile struct us_tracker_control *)(uintptr_t) \
	 (CORE1_SHARED_BLOCK_ADDR + US_TRACKER_CTRL_OFFSET))

/* The compounded int32 accumulator is banked (ADR-0003 amendment 2026-12-12,
 * A2).  Frame n compounds into ACC0/ACC1 by n & 1, the fabric derives that
 * bank from FRAME_SEQ itself, and FRAME_SEQ counts *completed* frames — so the
 * bank of the frame that just landed is US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ),
 * the same `(FRAME_SEQ - 1) & 1` a Core 0 consumer uses for PIXEL_POOL.
 *
 * The tracker reads the ROI immediately after FRAME_DONE, while the fabric is
 * already compounding the next frame into the other bank, so it must read the
 * completed bank or it reads a half-written image.  CORE1_ACC0 is bank 0 and
 * US_ACC_BANK_OFFSET() is the distance to bank 1 (0x126000 — the banks are not
 * adjacent, so it is not one bank's size). */
#define CORE1_ACC0 \
	((const volatile int32_t *)(uintptr_t) \
	 (US_POOL_PHYS_BASE + US_POOL_ACC_OFFSET))

static const volatile int32_t *acc_bank_base(uint32_t frame_seq)
{
	uintptr_t base = (uintptr_t)CORE1_ACC0 +
			 (uintptr_t)US_ACC_BANK_OFFSET(
				 US_BANK_OF_COMPLETED_FRAME(frame_seq));

	return (const volatile int32_t *)base;
}

#define CORE1_TASK_STACK_WORDS  512u
#define CORE1_TASK_PRIORITY     (tskIDLE_PRIORITY + 2u)

/* One-shot stack margin gate. The 512-word array is sized by the .bss budget,
 * and the link script cannot see how deep the tracker's call chain goes, so the
 * first completed frame measures uxTaskGetStackHighWaterMark() and asserts the
 * remainder. 64 words (256 B) is a floor, not the observed margin: it fires
 * only on a real regression, once, so steady state pays nothing for it. */
#define CORE1_TASK_STACK_MARGIN_WORDS  64u

_Static_assert(sizeof(struct core1_shared) <= US_TRACKER_SHARED_OFFSET,
	       "tracker telemetry would overwrite struct core1_shared");

static struct core1_gic s_gic;
static SemaphoreHandle_t s_frame_sem;
static StaticSemaphore_t s_frame_sem_buf;
static StaticTask_t s_task_tcb;
static StackType_t s_task_stack[CORE1_TASK_STACK_WORDS];

/* ~6.2 KiB of .bss: raw + smoothed depth profiles, never a frame. */
static wall_tracker_t s_tracker;
static uint32_t s_ctrl_seq;
static uint32_t s_ctrl_applied;

/* Counters kept in OCRAM; published to the shared block on every frame so the
 * Linux side reads one coherent structure instead of polling registers. */
static uint32_t s_frames;
static uint32_t s_irqs;
static uint32_t s_spurious;
static uint32_t s_stack_margin_checked;

/* ------------------------------------------------------------------------- */
/* Barriers                                                                  */
/* ------------------------------------------------------------------------- */
static inline void core1_dsb(void)
{
	__asm volatile("dsb" ::: "memory");
}

static inline void core1_dmb(void)
{
	__asm volatile("dmb" ::: "memory");
}

/* ------------------------------------------------------------------------- */
/* Hooks required by FreeRTOS                                                */
/* ------------------------------------------------------------------------- */

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
	(void)xTask;
	(void)pcTaskName;
	CORE1_SHARED->halt_reason = CORE1_HALT_ASSERT;
	taskDISABLE_INTERRUPTS();
	for (;;)
		__asm volatile("wfe");
}

void vApplicationMallocFailedHook(void)
{
	/* Static allocation only, so this indicates a config bug, not memory
	 * pressure. */
	CORE1_SHARED->halt_reason = CORE1_HALT_ASSERT;
	taskDISABLE_INTERRUPTS();
	for (;;)
		__asm volatile("wfe");
}

void core1_assert_failed(const char *file, int line)
{
	(void)file;
	(void)line;
	CORE1_SHARED->halt_reason = CORE1_HALT_ASSERT;
	taskDISABLE_INTERRUPTS();
	for (;;)
		__asm volatile("wfe");
}

void vApplicationIdleHook(void)
{
	/* WFI, not WFE: the idle task must still wake on the tick. */
	__asm volatile("wfi");
}

/* Static idle/timer task memory: required with configSUPPORT_STATIC_ALLOCATION
 * and configUSE_TIMERS. */
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
				   StackType_t **ppxIdleTaskStackBuffer,
				   uint32_t *pulIdleTaskStackSize)
{
	static StaticTask_t idle_tcb;
	static StackType_t idle_stack[configMINIMAL_STACK_SIZE];

	*ppxIdleTaskTCBBuffer = &idle_tcb;
	*ppxIdleTaskStackBuffer = idle_stack;
	*pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
				    StackType_t **ppxTimerTaskStackBuffer,
				    uint32_t *pulTimerTaskStackSize)
{
	static StaticTask_t timer_tcb;
	static StackType_t timer_stack[configTIMER_TASK_STACK_DEPTH];

	*ppxTimerTaskTCBBuffer = &timer_tcb;
	*ppxTimerTaskStackBuffer = timer_stack;
	*pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

/* ------------------------------------------------------------------------- */
/* Interrupt path                                                            */
/* ------------------------------------------------------------------------- */
/*
 * The ARM_CA9 port's FreeRTOS_IRQ_Handler reads ICCIAR, calls this function
 * with the raw acknowledge value, then writes ICCEOIR for us. So: handle,
 * clear the source, and never touch ICCIAR/ICCEOIR here.
 *
 * f2h_irq0 is level-sensitive and the fabric status register is W1C, so the
 * W1C write is what drops the line. Doing it before the EOI (which the port
 * issues on return) is the correct order: the line is already low when the
 * CPU interface deactivates the interrupt.
 */
void vApplicationIRQHandler(uint32_t ulICCIAR)
{
	uint32_t id = ulICCIAR & 0x3FFu;
	BaseType_t woken = pdFALSE;

	if (id == US_GIC_ID_SPURIOUS)
		return;

	if (id == US_GIC_ID_PPI_TIMER) {
		/* Clears the private timer ISR via configCLEAR_TICK_INTERRUPT()
		 * and bumps the tick. */
		FreeRTOS_Tick_Handler();
		return;
	}

	if (id == US_GIC_ID_CORE1) {
		uint32_t status;

		s_irqs++;
		status = us_csr_read(CORE1_CSR_BASE, US_CSR_IRQ_STATUS);

		if ((status & US_IRQ_FRAME_DONE_CORE1) != 0u) {
			us_csr_irq_ack(CORE1_CSR_BASE, US_IRQ_FRAME_DONE_CORE1);
			/* The port happens to execute DSB/ISB before it
			 * writes GICC_EOIR, so this pair is ordered today -
			 * but that is the port's private contract and it
			 * sits on the far side of the call. Put the barrier
			 * on the ack itself: the W1C de-assert is globally
			 * observed before anything else in the handler
			 * (including the yield path) can run, and the
			 * level-sensitive line is low before EOI deactivates
			 * it whatever the port does in between. */
			core1_dsb();
			xSemaphoreGiveFromISR(s_frame_sem, &woken);
			portYIELD_FROM_ISR(woken);
		} else {
			s_spurious++;
		}
	}
}

/* ------------------------------------------------------------------------- */
/* Tracker glue                                                              */
/* ------------------------------------------------------------------------- */
/*
 * Publish one frame of telemetry with a seqlock. The block is in
 * Non-Cacheable DDR3, so there is no cache maintenance, but the A9 write
 * buffer may still reorder: `dmb` between the sequence bump and the payload is
 * what makes a reader see either the old or the new snapshot.
 */
static void tracker_publish(const wall_result_t *res, uint32_t peak_env)
{
	volatile struct us_tracker_telemetry *t = CORE1_TELEMETRY;
	uint16_t seq = t->seq;

	t->seq = (uint16_t)(seq + 1u);
	core1_dmb();
	t->frame_seq = res->frame_seq;
	t->frames_tracked = res->frames_tracked;
	t->frames_missed = res->frames_missed;
	t->flags = res->flags;
	t->diameter_q6 = res->diameter_q6;
	t->anterior_depth_q6 = res->ant_depth_q6;
	t->posterior_depth_q6 = res->post_depth_q6;
	t->wall_velocity_q6 = res->wall_vel_q6;
	t->lumen_velocity_q6 = res->lumen_vel_q6;
	t->jitter_us_last = res->jitter_us_last;
	t->jitter_us_mean = res->jitter_us_mean;
	t->jitter_us_max = res->jitter_us_max;
	t->interval_us_last = res->interval_us_last;
	t->quality_q8 = res->quality_q8;
	t->peak_env = peak_env;
	t->scan_us = res->scan_us;
	t->ant_peak = res->ant_peak;
	t->post_peak = res->post_peak;
	t->noise_floor = res->noise_floor;
	t->control_seq = s_ctrl_applied;
	t->ant_z = res->ant_z;
	t->post_z = res->post_z;
	t->total_us = res->total_us;
	t->period_us = res->period_us;
	t->word_ns = s_tracker.ns_word;
	t->line_ns = s_tracker.ns_line;
	t->roi_cost = wall_tracker_scan_cost(&s_tracker.roi);
	t->roi_x0 = s_tracker.roi.x0;
	t->roi_x1 = s_tracker.roi.x1;
	t->roi_z0 = s_tracker.roi.z0;
	t->roi_z1 = s_tracker.roi.z1;
	t->roi_xstep = s_tracker.roi.xstep;
	t->roi_smooth = s_tracker.roi.smooth;
	t->use_lines = s_tracker.use_lines;
	core1_dmb();
	t->seq = (uint16_t)(seq + 2u);
}

/*
 * Poll the Core 0 -> Core 1 ROI mailbox. Core 0 writes the fields, then a
 * monotonically increasing `seq`; Core 1 reads seq, the fields and seq again so
 * a command written between those reads is retried on the next frame instead
 * of being applied half-way. An invalid ROI is acknowledged with a status and
 * the tracker keeps its previous configuration.
 */
static uint32_t tracker_poll_control(void)
{
	volatile struct us_tracker_control *c = CORE1_CTRL;
	wall_roi_t roi;
	uint32_t seq1;
	uint32_t seq2;
	uint32_t applied = 0u;
	int rc;

	seq1 = c->seq;
	core1_dmb();
	if (seq1 == s_ctrl_seq)
		return 0u;

	roi.x0 = c->roi_x0;
	roi.x1 = c->roi_x1;
	roi.z0 = c->roi_z0;
	roi.z1 = c->roi_z1;
	roi.ant0 = c->roi_ant0;
	roi.ant1 = c->roi_ant1;
	roi.post0 = c->roi_post0;
	roi.post1 = c->roi_post1;
	roi.min_span = c->roi_min_span;
	roi.max_span = c->roi_max_span;
	roi.min_contrast_q8 = c->roi_min_contrast_q8;
	roi.xstep = c->roi_xstep;
	roi.smooth = c->roi_smooth;
	roi.reserved = 0u;
	core1_dmb();
	seq2 = c->seq;

	if (seq1 != seq2)
		return 0u;	/* writer was mid-update; retry next frame */

	if (c->magic != US_TRACKER_CTRL_MAGIC ||
	    c->version != US_TRACKER_CTRL_VERSION) {
		c->status = US_TRACK_CFG_BAD_MAGIC;
		core1_dmb();
		c->applied_seq = seq1;
		s_ctrl_seq = seq1;
		return 0u;
	}

	/* Apply, then price it: a ROI that the fabric will overwrite while it
	 * is still being read is refused and the previous configuration is put
	 * back. Without this gate one stale mailbox command (a whole-depth
	 * strip, say) makes every scan cost more than a frame and Core 1
	 * silently drops two frames in three. */
	{
		wall_roi_t previous = s_tracker.roi;

		rc = wall_tracker_configure(&s_tracker, &roi);
		if (rc == WT_OK && wall_tracker_fits(&s_tracker, &roi) == 0) {
			(void)wall_tracker_configure(&s_tracker, &previous);
			rc = WT_ERR_TOO_LARGE;
		}
	}
	c->status = rc == WT_OK ? US_TRACK_CFG_OK : (uint32_t)rc;
	core1_dmb();
	c->applied_seq = seq1;
	/* Symmetry with tracker_publish(): the barrier before this store is what
	 * gives a reader status-before-applied_seq; this one closes the pair so
	 * neither store can be reordered past the next frame's writes. */
	core1_dmb();
	s_ctrl_seq = seq1;
	s_ctrl_applied = seq1;

	if (rc == WT_OK)
		applied = US_TRACK_FLAG_CTRL_APPLIED;

	return applied;
}

/* ------------------------------------------------------------------------- */
/* Non-cacheable read-cost probe                                             */
/* ------------------------------------------------------------------------- */
/*
 * ACC_POOL is non-cacheable, so every access is a bus transaction. The tracker
 * can read a 32-byte line in one load on ARM, but whether the A9 merges that
 * into one burst is a property of this SoC and this mapping, not something the
 * architecture document promises. Measure both patterns once at boot over 64
 * distinct lines (same 2 KiB of traffic each way), verify that the line reader
 * returns the same words as eight single loads, and hand the numbers to the
 * tracker. It then picks the faster mode for the configured ROI and can price
 * a ROI against the fabric race budget instead of guessing.
 */
#define CORE1_PROBE_LINES 64u
#define CORE1_PROBE_HZ_DIV (US_GTIMER_HZ / 1000000u)

static uint32_t ns_per_op(uint64_t ticks, uint32_t ops)
{
	uint64_t ns = (ticks * 1000u) / CORE1_PROBE_HZ_DIV;

	return ops == 0u ? 0u : (uint32_t)(ns / ops);
}

static void acc_read_probe(void)
{
	/* Latency probe only: bank 0 is as good as bank 1 for a line-vs-word
	 * comparison, and the probe runs outside the frame path. */
	const volatile int32_t *acc = CORE1_ACC0;
	volatile uint32_t sink = 0u;
	uint64_t t0;
	uint64_t t1;
	uint32_t ns_word;
	uint32_t ns_line;
	int32_t line[8];
	int32_t plain[8];
	uint32_t i;
	uint32_t j;
	int ok = 1;

	t0 = core1_gtimer_ticks();
	for (i = 0u; i < CORE1_PROBE_LINES; i++) {
		wall_tracker_read_line(line, acc + i * WT_FRAME_STRIDE);
		sink += (uint32_t)line[0] + (uint32_t)line[7];
	}
	t1 = core1_gtimer_ticks();
	ns_line = ns_per_op(t1 - t0, CORE1_PROBE_LINES);

	t0 = core1_gtimer_ticks();
	for (i = 0u; i < CORE1_PROBE_LINES; i++) {
		for (j = 0u; j < 8u; j++)
			sink += (uint32_t)acc[i * WT_FRAME_STRIDE + j];
	}
	t1 = core1_gtimer_ticks();
	ns_word = ns_per_op(t1 - t0, CORE1_PROBE_LINES * 8u);

	/* Self-check the inline assembly against plain loads on a real line. */
	wall_tracker_read_line(line, acc);
	for (j = 0u; j < 8u; j++)
		plain[j] = acc[j];
	for (j = 0u; j < 8u; j++) {
		if (line[j] != plain[j])
			ok = 0;
	}

	/* Keep both measurement loops from being optimised away. */
	if (sink == 0xFFFFFFFFu)
		ok = 0;

	wall_tracker_set_read_cost(&s_tracker, ns_word, ns_line, ok);
}

/* ------------------------------------------------------------------------- */
/* Tracking task                                                             */
/* ------------------------------------------------------------------------- */
static void tracking_task(void *arg)
{
	uint32_t angle, frame;
	uint32_t peak_env;
	uint32_t gt_hz;
	uint64_t last_now;
	uint32_t ctrl_flags;

	(void)arg;
	gt_hz = core1_gtimer_hz();
	last_now = core1_gtimer_ticks();

	for (;;) {
		wall_result_t res;
		uint64_t t_start;
		uint64_t now;
		uint64_t t0;
		uint64_t t1;
		uint32_t period_us;
		uint32_t rows;
		int rc;

		/* Timeout so a missing frame shows up as a stall in the shared
		 * block rather than a silent hang. */
		if (xSemaphoreTake(s_frame_sem, pdMS_TO_TICKS(200)) != pdTRUE)
			continue;

		t_start = core1_gtimer_ticks();

		frame = us_csr_read(CORE1_CSR_BASE, US_CSR_FRAME_SEQ);
		angle = us_csr_read(CORE1_CSR_BASE, US_CSR_ANGLE_SEQ);
		/* Same instant as FRAME_SEQ: reading it at publish time could
		 * pick up the next frame's peak, and the register is 18-bit. */
		peak_env = us_csr_read(CORE1_CSR_BASE, US_CSR_FRAME_PEAK_ENV) &
			   US_PEAK_ENV_MASK;

		s_frames++;
		CORE1_SHARED->frames_done = s_frames;
		CORE1_SHARED->irq_count = s_irqs;
		CORE1_SHARED->spurious_irq = s_spurious;
		CORE1_SHARED->last_frame = frame;
		CORE1_SHARED->last_angle = angle;
		CORE1_SHARED->n_pw = us_csr_read(CORE1_CSR_BASE, US_CSR_N_PW);

		/* Global timer, 64-bit, counting up: no 1 ms reload to hide
		 * whole milliseconds (see core1_tick.h). cycles_last is now a
		 * truthful per-frame interval in periph clock ticks. */
		now = core1_gtimer_ticks();
		CORE1_SHARED->cycles_last = now - last_now;
		period_us = (uint32_t)core1_ticks_to_us(now - last_now, gt_hz);
		last_now = now;

		ctrl_flags = tracker_poll_control();

		t0 = core1_gtimer_ticks();
		/* `frame` is the FRAME_SEQ snapshot taken on the line above, so
		 * the bank is the one the fabric finished writing and not the one
		 * it is compounding now (A2). */
		rc = wall_tracker_process(&s_tracker, acc_bank_base(frame),
					  WT_FRAME_STRIDE, frame, now, &res);
		t1 = core1_gtimer_ticks();

		if (rc < 0)
			continue;

		res.scan_us = (uint32_t)core1_ticks_to_us(t1 - t0, gt_hz);
		res.total_us = (uint32_t)core1_ticks_to_us(t1 - t_start, gt_hz);
		res.period_us = period_us;

		/* Late means the scan's per-row time is over the fabric's
		 * 20.48 us row time: the fabric will have re-written a row
		 * before this frame's copy of it was read. A long scan that
		 * still sweeps faster than the fabric is not late. */
		rows = (uint32_t)(s_tracker.roi.z1 - s_tracker.roi.z0) + 1u + 4u;
		if (res.scan_us > rows * WT_GUARD_ROW_US)
			res.flags |= US_TRACK_FLAG_SCAN_LATE;
		res.flags |= ctrl_flags;

		tracker_publish(&res, peak_env);

		/* One-shot stack margin gate, run after a real scan so the
		 * tracker's call chain is included. tskSET_NEW_STACKS_TO_KNOWN_VALUE
		 * is on because INCLUDE_uxTaskGetStackHighWaterMark is 1, which
		 * is what makes this measurement meaningful. */
		if (s_stack_margin_checked == 0u) {
			s_stack_margin_checked = 1u;
			configASSERT(uxTaskGetStackHighWaterMark(NULL) >=
				     CORE1_TASK_STACK_MARGIN_WORDS);
		}
	}
}

/* ------------------------------------------------------------------------- */
/* Boot                                                                      */
/* ------------------------------------------------------------------------- */
void core1_main(void)
{
	wall_roi_t roi;
	int rc;
	int trc;

	CORE1_SHARED->halt_reason = CORE1_HALT_NONE;
	CORE1_SHARED->magic = CORE1_SHARED_BLOCK_MAGIC;

	/* Everything the tracker publishes is a duration, and the private
	 * timer cannot provide one across its 1 ms reload. The global timer is
	 * 64-bit and free-running; if it does not move, refuse to boot rather
	 * than publish measurements that are wrong by whole milliseconds. */
	if (core1_gtimer_start() != 0) {
		CORE1_SHARED->halt_reason = CORE1_HALT_ASSERT;
		for (;;)
			__asm volatile("wfe");
	}

	/* Boot ROI: the carotid strip the product measures (17.5..29.2 mm).
	 * The ROI mailbox may replace it before the first frame; a payload
	 * that is invalid, too large or too slow is rejected there and leaves
	 * this configuration in place. */
	wall_tracker_carotid_defaults(&roi);
	trc = wall_tracker_init(&s_tracker, &roi, core1_gtimer_hz());
	if (trc != WT_OK) {
		CORE1_SHARED->halt_reason = CORE1_HALT_ASSERT;
		for (;;)
			__asm volatile("wfe");
	}

	/* Price the non-cacheable read path this frame is running on. */
	acc_read_probe();

	/* Do not acknowledge a mailbox command we have not validated; Core 1
	 * writes only applied_seq and status, Core 0 owns everything else. */
	s_ctrl_seq = 0u;
	s_ctrl_applied = 0u;

	s_frame_sem = xSemaphoreCreateBinaryStatic(&s_frame_sem_buf);
	configASSERT(s_frame_sem != NULL);

	core1_tick_init(US_MPU_TIMER_BASE, US_MPU_TIMER_HZ, configTICK_RATE_HZ);

	core1_gic_init_bases(&s_gic, US_GICD_BASE, US_GICC_BASE);
	core1_gic_cpu_init(&s_gic);

	/* Tick: PPI 29, banked per CPU, lowest usable priority. */
	core1_gic_enable_ppi(&s_gic, US_GIC_ID_PPI_TIMER, US_GIC_PRIO_TICK);

	/* The one shared interrupt Core 1 owns. Level-sensitive, targeted at
	 * CPU1, priority 0xC0 so the handler may use ...FromISR() APIs. */
	rc = core1_gic_enable_spi(&s_gic, US_GIC_ID_CORE1, US_GIC_PRIO_CORE1_IRQ,
				  US_GIC_TARGET_CPU1);
	if (rc != 0) {
		/* -1: the SPI is edge-triggered, which would lose interrupts
		 * that arrive while the handler runs. -2: wrong ID. Both are
		 * configuration errors we refuse to boot through. */
		CORE1_SHARED->halt_reason = CORE1_HALT_ASSERT;
		for (;;)
			__asm volatile("wfe");
	}

	/*
	 * Enable IRQ_STATUS[0]. This is the other half of the interrupt
	 * contract: the fabric gates irq0 with `IRQ_ENABLE(0)` and
	 * `CONTROL.IRQ_GLOBAL_EN`, and the driver deliberately enables only
	 * bits 1 and 2 (Core 0's frame-done and the error line) while
	 * preserving bit 0 across probe/remove. Nobody but Core 1 can set
	 * this bit, so without it the F2H line never asserts and the tracker
	 * only ever sees its 200 ms timeout -- the whole GIC 72 path is dead.
	 *
	 * Acknowledge any latch left over from a previous boot first: the GIC
	 * is level-sensitive and the source is W1C, so a stale bit would
	 * deliver one phantom frame.
	 *
	 * IRQ_ENABLE is write-1-to-set (ADR-0003 A5), so this is a single
	 * store: no read-modify-write, and Core 0's bits 1-2 cannot be lost to
	 * a read that raced its probe. The driver only ever sets bit 0 again
	 * after a soft reset cleared the whole mask (see us_bf_soft_reset()).
	 */
	us_csr_irq_ack(CORE1_CSR_BASE, US_IRQ_FRAME_DONE_CORE1);
	us_csr_irq_enable_set(CORE1_CSR_BASE, US_IRQ_FRAME_DONE_CORE1);

	configASSERT(xTaskCreateStatic(tracking_task, "track", CORE1_TASK_STACK_WORDS,
				       NULL, CORE1_TASK_PRIORITY, s_task_stack,
				       &s_task_tcb) != NULL);

	/*
	 * Publish the telemetry block last, and magic last of all. 'USTK' is
	 * Core 0's "Core 1 is alive and tracking" signal, so it must not appear
	 * before the interrupt path is actually ready: SPI 40 level-configured
	 * and enabled, IRQ_ENABLE[0] set, tracking task created. Writing it
	 * earlier made a Core 1 that had already halted with halt_reason = 2
	 * look healthy to us_daemon (journal 2026-11-25, G4). The payload goes
	 * first so a reader that sees the magic also sees the fields.
	 */
	CORE1_TELEMETRY->version = US_TRACKER_SHARED_VERSION;
	CORE1_TELEMETRY->seq = 0u;
	CORE1_TELEMETRY->timer_hz = core1_gtimer_hz();
	CORE1_TELEMETRY->flags = 0u;
	core1_dmb();
	CORE1_TELEMETRY->magic = US_TRACKER_SHARED_MAGIC;

	vTaskStartScheduler();

	/* Only reached if the scheduler could not start (no idle task, bad binary
	 * point, or a configASSERT fired). */
	CORE1_SHARED->halt_reason = CORE1_HALT_ASSERT;
	for (;;)
		__asm volatile("wfe");
}
