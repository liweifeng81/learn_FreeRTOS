/**
 * @file    freertos_hooks.c
 * @brief   FreeRTOS application hook functions and error handlers.
 *
 * Implements the callbacks that FreeRTOS invokes on stack overflow,
 * malloc failure, idle, and tick.  Also provides the configASSERT
 * error handler that halts the system while preserving debug info.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "data_types.h"
#include "led_task.h"
#include "main.h"
#include "shared_resources.h"

#include <string.h>
#include <stdio.h>

/* ── UART handle (defined in main.c / peripheral init) ─────────────── */

/* ── Private helpers ───────────────────────────────────────────────── */

/**
 * @brief  Best-effort UART error message (no mutex, system may be broken).
 *
 * Called from fault contexts where the scheduler may no longer be
 * running.  Attempts a blocking HAL transmit with a short timeout.
 */
static void ErrorLog(const char *msg)
{
    if (msg != NULL)
    {
        HAL_UART_Transmit(SharedResources_get_uart(), (const uint8_t *)msg,
                          (uint16_t)strlen(msg), 50);
    }
}

/* ── FreeRTOS hook implementations ─────────────────────────────────── */

/**
 * @brief  Called by the kernel when a stack overflow is detected.
 *
 * Logs the offending task name over UART (best-effort), sets the LED
 * to the ERROR pattern, and enters an infinite loop so that a debugger
 * can inspect the call stack.
 *
 * @param xTask      Handle of the offending task.
 * @param pcTaskName Human-readable name of the offending task.
 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;

    char buf[64];
    snprintf(buf, sizeof(buf),
             "\r\n[ERROR] Stack overflow in task: %s\r\n",
             pcTaskName ? pcTaskName : "unknown");
    ErrorLog(buf);

    /* Drive LED to error pattern directly via GPIO (scheduler may be dead) */
    TaskHandle_t ledHandle = LEDTask_GetHandle();
    if (ledHandle != NULL)
    {
        xTaskNotify(ledHandle, (uint32_t)LED_PATTERN_ERROR,
                    eSetValueWithOverwrite);
    }

    /* Halt — preserves registers for debugger inspection */
    for (;;)
    {
        __NOP();
    }
}

/**
 * @brief  Called by the kernel when pvPortMalloc returns NULL.
 *
 * Logs the failure over UART (best-effort), sets the LED to the ERROR
 * pattern, and enters an infinite loop.
 */
void vApplicationMallocFailedHook(void)
{
    ErrorLog("\r\n[ERROR] Malloc failed — heap exhausted\r\n");

    TaskHandle_t ledHandle = LEDTask_GetHandle();
    if (ledHandle != NULL)
    {
        xTaskNotify(ledHandle, (uint32_t)LED_PATTERN_ERROR,
                    eSetValueWithOverwrite);
    }

    for (;;)
    {
        __NOP();
    }
}

/**
 * @brief  Idle hook — called on each iteration of the idle task loop.
 *
 * Required when configUSE_IDLE_HOOK is 1.  Left empty; could be used
 * for low-power sleep entry in a production application.
 */
void vApplicationIdleHook(void)
{
    /* Nothing to do */
	__WFI();
}

/**
 * @brief  Tick hook — called from the tick interrupt.
 *
 * Required when configUSE_TICK_HOOK is 1.  Left empty; could be used
 * for lightweight periodic bookkeeping.
 */
void vApplicationTickHook(void)
{
    /* Nothing to do */
}

/* ── Static allocation callbacks (configSUPPORT_STATIC_ALLOCATION) ── */

#if configKERNEL_PROVIDED_STATIC_MEMORY != 1
/**
 * @brief  Provide memory for the Idle task when static allocation is enabled.
 *
 * Called by the kernel during vTaskStartScheduler() if
 * configSUPPORT_STATIC_ALLOCATION is 1.
 */
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t  **ppxIdleTaskStackBuffer,
                                   uint32_t      *pulIdleTaskStackSize)
{
    static StaticTask_t xIdleTaskTCB;
    static StackType_t  uxIdleTaskStack[configMINIMAL_STACK_SIZE];

    *ppxIdleTaskTCBBuffer   = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;
    *pulIdleTaskStackSize   = configMINIMAL_STACK_SIZE;
}

/**
 * @brief  Provide memory for the Timer task when static allocation is enabled.
 *
 * Called by the kernel during vTaskStartScheduler() if both
 * configSUPPORT_STATIC_ALLOCATION and configUSE_TIMERS are 1.
 */
void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t  **ppxTimerTaskStackBuffer,
                                    uint32_t      *pulTimerTaskStackSize)
{
    static StaticTask_t xTimerTaskTCB;
    static StackType_t  uxTimerTaskStack[configTIMER_TASK_STACK_DEPTH];

    *ppxTimerTaskTCBBuffer   = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;
    *pulTimerTaskStackSize   = configTIMER_TASK_STACK_DEPTH;
}
#endif
/* ── configASSERT error handler ────────────────────────────────────── */

/**
 * @brief  Called when a configASSERT() condition evaluates to false.
 *
 * Disables interrupts, logs the source location over UART (best-effort),
 * and halts in an infinite loop so that a debugger can inspect the
 * program counter and call stack.
 *
 * @param pcFile  Source file name where the assertion fired.
 * @param ulLine  Line number where the assertion fired.
 */
void vAssertCalled(const char *pcFile, unsigned long ulLine)
{
    taskDISABLE_INTERRUPTS();

    char buf[128];
    snprintf(buf, sizeof(buf),
             "\r\n[ASSERT] %s:%lu\r\n",
             pcFile ? pcFile : "??", ulLine);
    ErrorLog(buf);

    for (;;)
    {
        __NOP();
    }
}

void vConfigureTimerForRunTimeStats(void) { }
