/**
 * @file    FreeRTOSConfig.h
 * @brief   FreeRTOS kernel configuration for the STM32WBA demo application.
 *
 * Defines every configXXX macro required by the FreeRTOS kernel,
 * Cortex-M interrupt priority mappings, optional API includes, and
 * the configASSERT macro that routes to vAssertCalled().
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ── System clock (provided by CMSIS / HAL startup) ────────────────── */
extern uint32_t SystemCoreClock;

/* ── Core scheduler settings ───────────────────────────────────────── */
#define configUSE_PREEMPTION                     1
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0
#define configCPU_CLOCK_HZ                       (SystemCoreClock)
#define configTICK_RATE_HZ                       ((TickType_t)1000)
#define configMAX_PRIORITIES                     (7)
#define configMINIMAL_STACK_SIZE                 ((uint16_t)128)
#define configTOTAL_HEAP_SIZE                    ((size_t)(32 * 1024))  /* 32 KB */
#define configMAX_TASK_NAME_LEN                  (16)
#define configUSE_16_BIT_TICKS                   0

/* ── Synchronisation primitives ────────────────────────────────────── */
#define configUSE_MUTEXES                        1
#define configUSE_COUNTING_SEMAPHORES            1
#define configUSE_RECURSIVE_MUTEXES              1
#define configUSE_QUEUE_SETS                     1

/* ── Software timers ───────────────────────────────────────────────── */
#define configUSE_TIMERS                         1
#define configTIMER_TASK_PRIORITY                (2)
#define configTIMER_QUEUE_LENGTH                 (10)
#define configTIMER_TASK_STACK_DEPTH             (256)

/* ── Error detection ───────────────────────────────────────────────── */
#define configCHECK_FOR_STACK_OVERFLOW           2
#define configUSE_MALLOC_FAILED_HOOK             1

/* ── Runtime statistics ────────────────────────────────────────────── */
#define configGENERATE_RUN_TIME_STATS            1

/*
 * The run-time stats timer must be configured by the application.
 * TIM2 (or any free 32-bit timer) is a typical choice on STM32.
 * These macros are defined as externs so the actual timer setup
 * lives in the peripheral initialisation code.
 */
extern void     vConfigureTimerForRunTimeStats(void);
extern uint32_t ulGetRunTimeCounterValue(void);
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()  vConfigureTimerForRunTimeStats()
#define portGET_RUN_TIME_COUNTER_VALUE()           ulGetRunTimeCounterValue()

/* ── Memory allocation ─────────────────────────────────────────────── */
#define configSUPPORT_DYNAMIC_ALLOCATION         1
#define configSUPPORT_STATIC_ALLOCATION          1

/* ── Task notifications ────────────────────────────────────────────── */
#define configUSE_TASK_NOTIFICATIONS             1

/* ── Optional API functions to include ─────────────────────────────── */
#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelay                       1
#define INCLUDE_vTaskDelayUntil                  1
#define INCLUDE_xTaskGetSchedulerState           1
#define INCLUDE_uxTaskGetStackHighWaterMark       1
#define INCLUDE_xTimerPendFunctionCall           1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_xTaskResumeFromISR               1

#define configENABLE_FPU 	0
#define configENABLE_MPU 	0
#define configENABLE_TRUSTZONE 	0

#define configUSE_TRACE_FACILITY        1
#define configUSE_STATS_FORMATTING_FUNCTIONS  1
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS   5  // or however many you need
#define configCHECK_HANDLER_INSTALLATION  0


/* ── configASSERT ──────────────────────────────────────────────────── */
extern void vAssertCalled(const char *pcFile, unsigned long ulLine);
#define configASSERT(x)  if ((x) == 0) vAssertCalled(__FILE__, __LINE__)

/* ── Cortex-M interrupt priority configuration for STM32 ───────────── */

/*
 * STM32WBA uses 4 priority bits (16 levels).  The NVIC stores priority
 * in the upper nibble of an 8-bit register, so the shift count is 4.
 *
 * LIBRARY_LOWEST_INTERRUPT_PRIORITY:
 *   Lowest NVIC priority usable by FreeRTOS-managed interrupts (15).
 *
 * LIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY:
 *   Highest NVIC priority from which FreeRTOS API "FromISR" functions
 *   may be called.  Interrupts above this level (lower numeric value)
 *   are never masked by the kernel and cannot use FreeRTOS APIs.
 */
#ifdef __NVIC_PRIO_BITS
    #define configPRIO_BITS   __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS   4   /* STM32WBA default */
#endif

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5

#define configKERNEL_INTERRUPT_PRIORITY \
    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* ── Cortex-M specific: map FreeRTOS handlers to CMSIS names ───────── */
/*
#define SVC_Handler     vPortSVCHandler
#define PendSV_Handler  xPortPendSVHandler
#define SysTick_Handler xPortSysTickHandler
*/
//#define xPortSysTickHandler  _xPortSysTickHandler_unused

#endif /* FREERTOS_CONFIG_H */
