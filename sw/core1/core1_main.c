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

/* Core 1's view of the fabric CSR block (HPS-to-FPGA lightweight aperture). */
#define CORE1_CSR_BASE          ((uintptr_t)US_CSR_PHYS_BASE)

/* Shared telemetry block, Non-Cacheable reserved DDR3. */
#define CORE1_SHARED            ((volatile struct core1_shared *)CORE1_SHARED_BLOCK_ADDR)

#define CORE1_TASK_STACK_WORDS  512u
#define CORE1_TASK_PRIORITY     (tskIDLE_PRIORITY + 2u)

static struct core1_gic s_gic;
static SemaphoreHandle_t s_frame_sem;
static StaticSemaphore_t s_frame_sem_buf;
static StaticTask_t s_task_tcb;
static StackType_t s_task_stack[CORE1_TASK_STACK_WORDS];

/* Counters kept in OCRAM; published to the shared block on every frame so the
 * Linux side reads one coherent structure instead of polling registers. */
static uint32_t s_frames;
static uint32_t s_irqs;
static uint32_t s_spurious;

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
			xSemaphoreGiveFromISR(s_frame_sem, &woken);
			portYIELD_FROM_ISR(woken);
		} else {
			s_spurious++;
		}
	}
}

/* ------------------------------------------------------------------------- */
/* Tracking task                                                             */
/* ------------------------------------------------------------------------- */
static void tracking_task(void *arg)
{
	uint32_t angle, frame;
	uint32_t last_counter;

	(void)arg;
	last_counter = core1_tick_counter();

	for (;;) {
		/* Timeout so a missing frame shows up as a stall in the shared
		 * block rather than a silent hang. */
		if (xSemaphoreTake(s_frame_sem, pdMS_TO_TICKS(200)) != pdTRUE)
			continue;

		frame = us_csr_read(CORE1_CSR_BASE, US_CSR_FRAME_SEQ);
		angle = us_csr_read(CORE1_CSR_BASE, US_CSR_ANGLE_SEQ);

		s_frames++;
		CORE1_SHARED->frames_done = s_frames;
		CORE1_SHARED->irq_count = s_irqs;
		CORE1_SHARED->spurious_irq = s_spurious;
		CORE1_SHARED->last_frame = frame;
		CORE1_SHARED->last_angle = angle;
		CORE1_SHARED->n_pw = us_csr_read(CORE1_CSR_BASE, US_CSR_N_PW);

		{
			uint32_t now = core1_tick_counter();

			CORE1_SHARED->cycles_last =
				(uint32_t)(last_counter - now);
			last_counter = now;
		}

		/*
		 * TODO(physiological tracking): read the compounded frame from
		 * the reserved pool, NOT from the fabric. Two candidate homes
		 * are still open in ADR-0002:
		 *   - decimated int32 accumulator tiles (small, but the pool is
		 *     in Non-Cacheable DDR3, so every read is uncached),
		 *   - 8-bit pixel frames at 0.235 dB/LSB (already compressed -
		 *     fine for displacement estimation, lossy for strain).
		 * Both fit in the 64 KiB OCRAM only in small strips; keep the
		 * strip size a build-time constant and assert it against the
		 * linker's __stack_top budget when this is implemented.
		 */
	}
}

/* ------------------------------------------------------------------------- */
/* Boot                                                                      */
/* ------------------------------------------------------------------------- */
void core1_main(void)
{
	int rc;

	CORE1_SHARED->halt_reason = CORE1_HALT_NONE;
	CORE1_SHARED->magic = CORE1_SHARED_BLOCK_MAGIC;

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

	configASSERT(xTaskCreateStatic(tracking_task, "track", CORE1_TASK_STACK_WORDS,
				       NULL, CORE1_TASK_PRIORITY, s_task_stack,
				       &s_task_tcb) != NULL);

	vTaskStartScheduler();

	/* Only reached if the scheduler could not start (no idle task, bad binary
	 * point, or a configASSERT fired). */
	CORE1_SHARED->halt_reason = CORE1_HALT_ASSERT;
	for (;;)
		__asm volatile("wfe");
}
