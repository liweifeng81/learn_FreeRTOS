/**
 * @file    processing_task.c
 * @brief   Sensor data processing task implementation.
 *
 * Waits for the data-ready semaphore, acquires the resource-pool
 * counting semaphore, receives a SensorData_t pointer from the
 * sensor queue, applies an exponential moving average (EMA) filter,
 * determines the LED pattern based on the alert threshold, frees
 * the received data, and notifies the logger and LED tasks.
 */

#include "processing_task.h"
#include "app_config.h"
#include "data_types.h"
#include "shared_resources.h"

/* ── Forward declarations for tasks created in later modules ───────── */
extern TaskHandle_t LoggerTask_GetHandle(void);
extern TaskHandle_t LEDTask_GetHandle(void);

/* ── Static state ──────────────────────────────────────────────────── */
static TaskHandle_t processingTaskHandle = NULL;
static uint32_t processedCount = 0;

/* ── Public API ────────────────────────────────────────────────────── */

void ProcessingTask_Init(void)
{
    BaseType_t result = xTaskCreate(
        ProcessingTask_Entry,
        "Processing",
        PROCESSING_TASK_STACK_SIZE,
        NULL,
        TASK_PRIORITY_MEDIUM,
        &processingTaskHandle);
    configASSERT(result == pdPASS);
}

void ProcessingTask_Entry(void *pvParameters)
{
    (void)pvParameters;

    SensorData_t *pData = NULL;
    float movingAvg = 0.0f;
    const float alpha = 0.2f;

    for (;;)
    {
        /* Wait for data-ready signal from sensor task */
        xSemaphoreTake(SharedResources_GetDataReadySem(), portMAX_DELAY);

        /* Acquire resource pool slot (counting semaphore) */
        xSemaphoreTake(SharedResources_GetResourcePoolSem(), portMAX_DELAY);

        /* Receive data pointer from queue */
        if (xQueueReceive(SharedResources_GetSensorQueue(), &pData,
                          pdMS_TO_TICKS(100)) == pdPASS)
        {
            /* Apply exponential moving average filter */
            movingAvg = alpha * pData->voltage + (1.0f - alpha) * movingAvg;

            /* Determine LED pattern based on threshold */
            LEDPattern_t pattern = LED_PATTERN_ACTIVE;
            if (movingAvg > SENSOR_ALERT_THRESHOLD_V)
            {
                pattern = LED_PATTERN_ALERT;
            }

            processedCount++;

            /* Free the dynamically allocated sensor data */
            vPortFree(pData);
            pData = NULL;

            /* Notify downstream tasks */
            xTaskNotifyGive(LoggerTask_GetHandle());
            xTaskNotify(LEDTask_GetHandle(), (uint32_t)pattern,
                        eSetValueWithOverwrite);
        }

        /* Release resource pool slot */
        xSemaphoreGive(SharedResources_GetResourcePoolSem());
    }
}

TaskHandle_t ProcessingTask_GetHandle(void)
{
    return processingTaskHandle;
}

uint32_t ProcessingTask_GetProcessedCount(void)
{
    return processedCount;
}
