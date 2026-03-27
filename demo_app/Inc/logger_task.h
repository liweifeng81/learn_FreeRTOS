/**
 * @file    logger_task.h
 * @brief   Public API for the logger output task.
 *
 * Receives notifications from the processing task and outputs
 * formatted log messages over UART, protected by the shared
 * UART mutex.
 */

#ifndef LOGGER_TASK_H
#define LOGGER_TASK_H

#include "FreeRTOS.h"
#include "task.h"

/**
 * @brief  Create the logger task.
 *
 * Calls xTaskCreate with the configured stack size and priority.
 * Halts via configASSERT if creation fails.
 * Must be called before vTaskStartScheduler().
 */
void LoggerTask_Init(void);

/**
 * @brief  Logger task entry point (infinite loop).
 *
 * Blocks on ulTaskNotifyTake waiting for processing events,
 * acquires the UART mutex, formats and transmits a log message
 * via HAL_UART, then releases the mutex.
 *
 * @param pvParameters  Unused (NULL).
 */
void LoggerTask_Entry(void *pvParameters);

/**
 * @brief  Get the logger task handle.
 * @return TaskHandle_t  Handle to the logger task.
 */
TaskHandle_t LoggerTask_GetHandle(void);

#endif /* LOGGER_TASK_H */
