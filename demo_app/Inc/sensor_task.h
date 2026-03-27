/**
 * @file    sensor_task.h
 * @brief   Public API for the sensor data acquisition task.
 *
 * Periodically reads the ADC, packages readings into SensorData_t
 * structs, and sends them to the sensor queue for downstream
 * processing.
 */

#ifndef SENSOR_TASK_H
#define SENSOR_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>

/**
 * @brief  Create the sensor task.
 *
 * Calls xTaskCreate with the configured stack size and priority.
 * Halts via configASSERT if creation fails.
 * Must be called before vTaskStartScheduler().
 */
void SensorTask_Init(void);

/**
 * @brief  Sensor task entry point (infinite loop).
 *
 * Reads the ADC at a configurable period using vTaskDelayUntil,
 * allocates a SensorData_t, populates it, and sends the pointer
 * to the sensor queue.
 *
 * @param pvParameters  Unused (NULL).
 */
void SensorTask_Entry(void *pvParameters);

/**
 * @brief  Get the sensor task handle.
 * @return TaskHandle_t  Handle to the sensor task.
 */
TaskHandle_t SensorTask_GetHandle(void);

/**
 * @brief  Change the sensor sampling period at runtime.
 * @param  periodMs  New sampling period in milliseconds.
 */
void SensorTask_SetSampleRate(uint32_t periodMs);

#endif /* SENSOR_TASK_H */
