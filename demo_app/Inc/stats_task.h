/**
 * @file    stats_task.h
 * @brief   Public API for the runtime statistics reporting task.
 *
 * Collects FreeRTOS runtime statistics (task count, heap usage,
 * optional per-task run-time stats) and outputs them over UART
 * when triggered by the software timer or the CLI.
 */

#ifndef STATS_TASK_H
#define STATS_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

/**
 * @brief  Create the stats task and start the stats timer.
 *
 * Calls xTaskCreate with the configured stack size and priority,
 * then starts the stats software timer via xTimerStart.
 * Halts via configASSERT if task creation fails.
 * Must be called after SharedResources_Init() and before
 * vTaskStartScheduler().
 */
void StatsTask_Init(void);

/**
 * @brief  Stats task entry point (infinite loop).
 *
 * Blocks on ulTaskNotifyTake, gathers runtime statistics,
 * acquires the UART mutex, formats and transmits a stats
 * report, then releases the mutex.
 *
 * @param pvParameters  Unused (NULL).
 */
void StatsTask_Entry(void *pvParameters);

/**
 * @brief  Get the stats task handle.
 * @return TaskHandle_t  Handle to the stats task.
 */
TaskHandle_t StatsTask_GetHandle(void);

/**
 * @brief  Get the stats software timer handle.
 * @return TimerHandle_t  Handle to the stats timer.
 */
TimerHandle_t StatsTask_GetTimerHandle(void);

#endif /* STATS_TASK_H */
