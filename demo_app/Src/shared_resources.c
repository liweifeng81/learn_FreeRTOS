/**
 * @file    shared_resources.c
 * @brief   Creates and stores all shared FreeRTOS kernel objects.
 *
 * Every queue, mutex, semaphore, and software timer used across
 * multiple tasks is created here in SharedResources_Init() and
 * exposed through getter functions.
 */

#include "shared_resources.h"
#include "app_config.h"
#include "stats_task.h"

/* ── Forward declaration for the timer callback ────────────────────── */
static void StatsTimer_Callback(TimerHandle_t xTimer);

/* ── Static handles (file scope) ───────────────────────────────────── */
static QueueHandle_t     sensorQueue    = NULL;
static SemaphoreHandle_t uartMutex      = NULL;
static SemaphoreHandle_t dataReadySem   = NULL;
static SemaphoreHandle_t resourcePoolSem = NULL;
static TimerHandle_t     statsTimer     = NULL;

/* ── Initialisation ────────────────────────────────────────────────── */

void SharedResources_Init(void)
{
    /* Message queue: carries SensorData_t pointers */
    sensorQueue = xQueueCreate(SENSOR_QUEUE_LENGTH, SENSOR_QUEUE_ITEM_SIZE);
    configASSERT(sensorQueue != NULL);

    /* Mutex: protects UART peripheral access (priority inheritance) */
    uartMutex = xSemaphoreCreateMutex();
    configASSERT(uartMutex != NULL);

    /* Binary semaphore: signals data ready (starts empty / taken) */
    dataReadySem = xSemaphoreCreateBinary();
    configASSERT(dataReadySem != NULL);

    /* Counting semaphore: resource pool with max concurrent access */
    resourcePoolSem = xSemaphoreCreateCounting(
        RESOURCE_POOL_MAX_COUNT, RESOURCE_POOL_MAX_COUNT);
    configASSERT(resourcePoolSem != NULL);

    /* Software timer: periodic stats reporting (auto-reload, not started) */
    statsTimer = xTimerCreate(
        "StatsTimer",
        pdMS_TO_TICKS(STATS_TIMER_PERIOD_MS),
        pdTRUE,   /* Auto-reload */
        NULL,
        StatsTimer_Callback);
    configASSERT(statsTimer != NULL);
}

/* ── Getter functions ──────────────────────────────────────────────── */

QueueHandle_t SharedResources_GetSensorQueue(void)
{
    return sensorQueue;
}

SemaphoreHandle_t SharedResources_GetUartMutex(void)
{
    return uartMutex;
}

SemaphoreHandle_t SharedResources_GetDataReadySem(void)
{
    return dataReadySem;
}

SemaphoreHandle_t SharedResources_GetResourcePoolSem(void)
{
    return resourcePoolSem;
}

TimerHandle_t SharedResources_GetStatsTimer(void)
{
    return statsTimer;
}

/* ── Timer callback ────────────────────────────────────────────────── */

/**
 * @brief  Stats timer callback — runs in timer daemon context.
 *
 * Sends a task notification to the Stats_Task.  Must NOT call any
 * blocking FreeRTOS API.  The actual stats gathering happens in the
 * Stats_Task itself.
 */
static void StatsTimer_Callback(TimerHandle_t xTimer)
{
    (void)xTimer;
    xTaskNotifyGive(StatsTask_GetHandle());
}

UART_HandleTypeDef *SharedResources_get_uart() {
	extern UART_HandleTypeDef hlpuart1;
	return &hlpuart1;
}
