/**
 * @file    processing_task.h
 * @brief   Public API for the sensor data processing task.
 *
 * Receives sensor data from the queue, applies an EMA filter,
 * determines the LED pattern based on a voltage threshold, and
 * notifies the logger and LED tasks.
 */

#ifndef PROCESSING_TASK_H
#define PROCESSING_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>

/**
 * @brief  Create the processing task.
 *
 * Calls xTaskCreate with the configured stack size and priority.
 * Halts via configASSERT if creation fails.
 * Must be called before vTaskStartScheduler().
 */
void ProcessingTask_Init(void);

/**
 * @brief  Processing task entry point (infinite loop).
 *
 * Waits on the data-ready semaphore, acquires the resource pool
 * counting semaphore, receives a SensorData_t pointer from the
 * queue, applies an EMA filter, determines the LED pattern,
 * frees the data, and notifies downstream tasks.
 *
 * @param pvParameters  Unused (NULL).
 */
void ProcessingTask_Entry(void *pvParameters);

/**
 * @brief  Get the processing task handle.
 * @return TaskHandle_t  Handle to the processing task.
 */
TaskHandle_t ProcessingTask_GetHandle(void);

/**
 * @brief  Get the number of sensor readings processed so far.
 * @return uint32_t  Monotonically increasing processed count.
 */
uint32_t ProcessingTask_GetProcessedCount(void);

#endif /* PROCESSING_TASK_H */
