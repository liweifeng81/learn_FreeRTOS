/**
 * @file    logger_task.c
 * @brief   Logger output task implementation.
 *
 * Blocks on task notifications from the processing task, acquires
 * the UART mutex with a timeout, formats a timestamped log message,
 * and transmits it over UART.  Skips output if the mutex cannot be
 * acquired within the timeout window.
 */

#include "logger_task.h"
#include "app_config.h"
#include "shared_resources.h"
#include "main.h"

#include <stdio.h>
#include <string.h>

/* ── Extern HAL handles ────────────────────────────────────────────── */
extern UART_HandleTypeDef huart1;

/* ── Static state ──────────────────────────────────────────────────── */
static TaskHandle_t loggerTaskHandle = NULL;

/* ── Public API ────────────────────────────────────────────────────── */

void LoggerTask_Init(void)
{
    BaseType_t result = xTaskCreate(
        LoggerTask_Entry,
        "Logger",
        LOGGER_TASK_STACK_SIZE,
        NULL,
        TASK_PRIORITY_LOW,
        &loggerTaskHandle);
    configASSERT(result == pdPASS);
}

void LoggerTask_Entry(void *pvParameters)
{
    (void)pvParameters;

    char buf[128];

    for (;;)
    {
        /* Block until notified by the processing task */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        /* Acquire UART mutex with 500 ms timeout */
        if (xSemaphoreTake(SharedResources_GetUartMutex(),
                           pdMS_TO_TICKS(500)) == pdPASS)
        {
            /* Format timestamped log message */
            int len = snprintf(buf, sizeof(buf),
                               "[%lu] LOG: data processed\r\n",
                               (unsigned long)xTaskGetTickCount());

            HAL_UART_Transmit(&huart1, (uint8_t *)buf,
                              (uint16_t)len, HAL_MAX_DELAY);

            xSemaphoreGive(SharedResources_GetUartMutex());
        }
        /* Mutex not acquired within timeout — skip this log output */
    }
}

TaskHandle_t LoggerTask_GetHandle(void)
{
    return loggerTaskHandle;
}
