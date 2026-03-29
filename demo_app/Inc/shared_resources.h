/**
 * @file    shared_resources.h
 * @brief   Public API for the shared FreeRTOS kernel objects module.
 *
 * Centralises creation and access to all shared FreeRTOS objects
 * (queues, semaphores, mutexes, timers).  Call SharedResources_Init()
 * once before vTaskStartScheduler().
 */

#ifndef SHARED_RESOURCES_H
#define SHARED_RESOURCES_H

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"
#include "main.h"

/**
 * @brief  Create every shared kernel object.
 *
 * Must be called exactly once, before the scheduler is started.
 * Halts via configASSERT if any creation fails.
 */
void SharedResources_Init(void);

/**
 * @brief  Get the sensor data message queue handle.
 * @return QueueHandle_t  Handle to the sensor queue.
 */
QueueHandle_t SharedResources_GetSensorQueue(void);

/**
 * @brief  Get the UART mutex handle (priority-inheritance mutex).
 * @return SemaphoreHandle_t  Handle to the UART mutex.
 */
SemaphoreHandle_t SharedResources_GetUartMutex(void);

/**
 * @brief  Get the data-ready binary semaphore handle.
 * @return SemaphoreHandle_t  Handle to the binary semaphore.
 */
SemaphoreHandle_t SharedResources_GetDataReadySem(void);

/**
 * @brief  Get the resource-pool counting semaphore handle.
 * @return SemaphoreHandle_t  Handle to the counting semaphore.
 */
SemaphoreHandle_t SharedResources_GetResourcePoolSem(void);

/**
 * @brief  Get the statistics software timer handle.
 * @return TimerHandle_t  Handle to the stats timer.
 */
TimerHandle_t SharedResources_GetStatsTimer(void);

UART_HandleTypeDef *SharedResources_get_uart();

#endif /* SHARED_RESOURCES_H */
