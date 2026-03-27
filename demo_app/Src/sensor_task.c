/**
 * @file    sensor_task.c
 * @brief   Sensor data acquisition task implementation.
 *
 * Periodically reads the ADC peripheral, packages the raw value and
 * converted voltage into a dynamically allocated SensorData_t, and
 * sends the pointer through the sensor queue.  Signals the data-ready
 * binary semaphore on success; frees memory on queue-full failure.
 */

#include "sensor_task.h"
#include "app_config.h"
#include "data_types.h"
#include "shared_resources.h"
#include "main.h"

/* ── Extern HAL handles ────────────────────────────────────────────── */
extern ADC_HandleTypeDef hadc4;

/* ── Static state ──────────────────────────────────────────────────── */
static TaskHandle_t sensorTaskHandle = NULL;
static volatile uint32_t samplePeriodMs = SENSOR_SAMPLE_PERIOD_MS;

/* ── Public API ────────────────────────────────────────────────────── */

void SensorTask_Init(void)
{
    BaseType_t result = xTaskCreate(
        SensorTask_Entry,
        "Sensor",
        SENSOR_TASK_STACK_SIZE,
        NULL,
        TASK_PRIORITY_HIGH,
        &sensorTaskHandle);
    configASSERT(result == pdPASS);
}

void SensorTask_Entry(void *pvParameters)
{
    (void)pvParameters;

    TickType_t xLastWakeTime = xTaskGetTickCount();
    uint8_t sequenceNum = 0;

    for (;;)
    {
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(samplePeriodMs));

        /* Allocate sensor data from heap */
        SensorData_t *pData = pvPortMalloc(sizeof(SensorData_t));
        if (pData == NULL)
        {
            /* Memory exhausted — skip this sample */
            continue;
        }

        /* Read ADC */
        HAL_ADC_Start(&hadc4);
        HAL_ADC_PollForConversion(&hadc4, HAL_MAX_DELAY);
        uint16_t rawAdc = (uint16_t)HAL_ADC_GetValue(&hadc4);

        /* Populate data structure */
        pData->timestamp   = xTaskGetTickCount();
        pData->adcRawValue = rawAdc;
        pData->voltage     = (float)rawAdc * 3.3f / 4095.0f;
        pData->channelId   = 0;
        pData->sequenceNum = sequenceNum++;

        /* Send pointer to queue with 100 ms timeout */
        if (xQueueSend(SharedResources_GetSensorQueue(), &pData,
                        pdMS_TO_TICKS(100)) == pdPASS)
        {
            /* Signal processing task that data is available */
            xSemaphoreGive(SharedResources_GetDataReadySem());
        }
        else
        {
            /* Queue full — free memory to prevent leak */
            vPortFree(pData);
        }
    }
}

TaskHandle_t SensorTask_GetHandle(void)
{
    return sensorTaskHandle;
}

void SensorTask_SetSampleRate(uint32_t periodMs)
{
    samplePeriodMs = periodMs;
}
