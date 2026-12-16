/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * FreeRTOSConfig.h - Core 1 (Cyclone V SE A4 HPS, Cortex-A9, ARM_CA9 port).
 *
 * Validated against FreeRTOS-Kernel 11.x portable/GCC/ARM_CA9:
 *   - configINTERRUPT_CONTROLLER_* are mandatory for that port,
 *   - configUNIQUE_INTERRUPT_PRIORITIES must match the GIC's implemented
 *     priority bits (the port reads GICD_IPRIORITYR[0] back and asserts),
 *   - configMAX_API_CALL_INTERRUPT_PRIORITY must be > half of that, and an
 *     ISR that calls an ...FromISR() API must have a numerically greater or
 *     equal priority value (192 for level 32).
 *
 * Interrupt wiring is locked by CONTRIBUTING.md #8. Core 1 owns exactly one shared
 * interrupt, GIC 72 (SPI 40, f2h_irq0[0]); Core 0 owns GIC 73.
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "core1_tick.h"

/* ---- scheduler ---------------------------------------------------------- */
#define configUSE_PREEMPTION                    1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      US_CORE1_CPU_HZ
#define configTICK_RATE_HZ                      ( 1000 )
#define configMAX_PRIORITIES                    ( 8 )
#define configMINIMAL_STACK_SIZE                ( ( uint16_t ) 512 )
#define configMAX_TASK_NAME_LEN                 ( 16 )
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 0
#define configUSE_TASK_NOTIFICATIONS            1
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_QUEUE_SETS                    0
#define configQUEUE_REGISTRY_SIZE               8
#define configUSE_TIME_SLICING                  1
#define configUSE_NEWLIB_REENTRANT              0

/* ---- static allocation: no heap churn in a 64 KiB world ------------------ */
#define configSUPPORT_STATIC_ALLOCATION         1
#define configSUPPORT_DYNAMIC_ALLOCATION        0
#define configTOTAL_HEAP_SIZE                   ( 0 )   /* unused           */
#define configAPPLICATION_ALLOCATED_HEAP        0

/* ---- software timers ---------------------------------------------------- */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                8
#define configTIMER_TASK_STACK_DEPTH            ( configMINIMAL_STACK_SIZE )

/* ---- hooks and checks --------------------------------------------------- */
#define configUSE_IDLE_HOOK                     1
#define configUSE_TICK_HOOK                     0
#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_MALLOC_FAILED_HOOK            1
#define configUSE_DAEMON_TASK_STARTUP_HOOK      0
#define configUSE_TRACE_FACILITY                0
#define configUSE_STATS_FORMATTING_FUNCTIONS    0
#define configGENERATE_RUN_TIME_STATS           0

/* ---- GIC-390 ------------------------------------------------------------ */
/* GICD 0xFFFED000 / GICC 0xFFFEC100: TRM 09 p.10-72, Table 10-16 (agrees with
 * linux-socfpga socfpga.dtsi:49-55).
 * The offset is written as a negative addend so it is exact in both 32- and
 * 64-bit arithmetic: 0xFFFEC100 is BELOW 0xFFFED000, unlike the Zynq layout
 * the port is developed against. */
#define configINTERRUPT_CONTROLLER_BASE_ADDRESS         ( 0xFFFED000UL )
#define configINTERRUPT_CONTROLLER_CPU_INTERFACE_OFFSET ( -0x0F00 )

#define configUNIQUE_INTERRUPT_PRIORITIES       ( 32 )
#define configMAX_API_CALL_INTERRUPT_PRIORITY   ( 24 )  /* 24 << 3 = 0xC0   */

/* The private timer is the tick; core1_tick.c owns the registers. */
#define configSETUP_TICK_INTERRUPT()            core1_tick_start()
#define configCLEAR_TICK_INTERRUPT()            core1_tick_clear()

/* No FPU use on Core 1: the datapath is fixed point (ADR-0002 #4) and the
 * tracking skeleton only touches integers, so we never pay the VFP context
 * save in the IRQ path. FreeRTOS-Kernel 11 rejects 0 ("must be 1, 2, or left
 * undefined"); 1 is the value that means "created without an FPU context, and
 * a task must call vPortTaskUsesFPU() before touching VFP". No task here does,
 * so the switch never saves VFP unless one opts in. */
#define configUSE_TASK_FPU_SUPPORT              1

/* ---- misc --------------------------------------------------------------- */
#define configUSE_CO_ROUTINES                   0
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     0
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_xSemaphoreGetMutexHolder        0
#define INCLUDE_xTaskGetIdleTaskHandle          0

/* ---- assert ------------------------------------------------------------- */
void core1_assert_failed(const char *file, int line);
#define configASSERT( x )                                            \
	do {                                                         \
		if( ( x ) == 0 ) {                                   \
			core1_assert_failed( __FILE__, __LINE__ );   \
		}                                                    \
	} while( 0 )

#endif /* FREERTOS_CONFIG_H */
