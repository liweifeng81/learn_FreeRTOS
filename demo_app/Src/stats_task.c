/**
 * @file    stats_task.c
 * @brief   Runtime statistics reporting task implementation.
 *
 * Blocks on task notifications (sent by the stats software timer
 * callback or the CLI "stats" command), gathers FreeRTOS runtime
 * statistics, and outputs a formatted report over UART while
 * holding the UART mutex.
 */

#include "stats_task.h"
#include "app_config.h"
#include "shared_resources.h"
#include "main.h"

#include <stdio.h>
#include <string.h>

/* ── Extern HAL handles ────────────────────────────────────────────── */

/* ── Static state ──────────────────────────────────────────────────── */
static TaskHandle_t statsTaskHandle = NULL;

/* ── Public API ────────────────────────────────────────────────────── */

void StatsTask_Init(void)
{
    BaseType_t result = xTaskCreate(
        StatsTask_Entry,
        "Stats",
        STATS_TASK_STACK_SIZE,
        NULL,
        TASK_PRIORITY_LOW,
        &statsTaskHandle);
    configASSERT(result == pdPASS);

    /* Start the stats timer (created in SharedResources_Init) */
    xTimerStart(SharedResources_GetStatsTimer(), 0);
}

void StatsTask_Entry(void *pvParameters)
{
    (void)pvParameters;

    char buf[256];

    for (;;)
    {
        /* Block until notified by timer callback or CLI */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        /* Gather runtime statistics */
        UBaseType_t taskCount       = uxTaskGetNumberOfTasks();
        size_t      freeHeap        = xPortGetFreeHeapSize();
        size_t      minEverFreeHeap = xPortGetMinimumEverFreeHeapSize();

        /* Acquire UART mutex with 500 ms timeout */
        if (xSemaphoreTake(SharedResources_GetUartMutex(),
                           pdMS_TO_TICKS(500)) == pdPASS)
        {
            int len = snprintf(buf, sizeof(buf),
                "\r\n=== System Stats ===\r\n"
                "  Uptime (ticks) : %lu\r\n"
                "  Task count     : %lu\r\n"
                "  Free heap      : %lu bytes\r\n"
                "  Min-ever heap  : %lu bytes\r\n",
                (unsigned long)xTaskGetTickCount(),
                (unsigned long)taskCount,
                (unsigned long)freeHeap,
                (unsigned long)minEverFreeHeap);

            HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)buf,
                              (uint16_t)len, HAL_MAX_DELAY);

#if (configGENERATE_RUN_TIME_STATS == 1)
            {
                /* Use a separate buffer for run-time stats table */
                static char rtBuf[512];
                vTaskGetRunTimeStats(rtBuf);

                int hdrLen = snprintf(buf, sizeof(buf),
                    "  --- Run-Time Stats ---\r\n");
                HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)buf,
                                  (uint16_t)hdrLen, HAL_MAX_DELAY);
                HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)rtBuf,
                                  (uint16_t)strlen(rtBuf), HAL_MAX_DELAY);
            }
#endif

            len = snprintf(buf, sizeof(buf),
                "====================\r\n\r\n");
            HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)buf,
                              (uint16_t)len, HAL_MAX_DELAY);

            xSemaphoreGive(SharedResources_GetUartMutex());
        }
        /* Mutex not acquired within timeout — skip this stats output */
    }
}

TaskHandle_t StatsTask_GetHandle(void)
{
    return statsTaskHandle;
}

TimerHandle_t StatsTask_GetTimerHandle(void)
{
    return SharedResources_GetStatsTimer();
}
