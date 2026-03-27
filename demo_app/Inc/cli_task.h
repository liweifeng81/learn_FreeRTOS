/**
 * @file    cli_task.h
 * @brief   Public API for the UART-based CLI task.
 *
 * Provides a command-line interface over UART for runtime interaction.
 * Supports commands: status, stats, priority, demo, help.
 * Wakes on UART RX interrupt via task notification.
 */

#ifndef CLI_TASK_H
#define CLI_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include "data_types.h"

/**
 * @brief  Create the CLI task.
 *
 * Calls xTaskCreate with the configured stack size and priority.
 * Halts via configASSERT if creation fails.
 * Must be called before vTaskStartScheduler().
 */
void CLITask_Init(void);

/**
 * @brief  CLI task entry point (infinite loop).
 *
 * Blocks on task notification from UART RX ISR, reads received
 * characters, parses the command, and executes the appropriate action.
 *
 * @param pvParameters  Unused (NULL).
 */
void CLITask_Entry(void *pvParameters);

/**
 * @brief  Get the CLI task handle.
 * @return TaskHandle_t  Handle to the CLI task.
 */
TaskHandle_t CLITask_GetHandle(void);

/**
 * @brief  Notify the CLI task from a UART RX ISR.
 *
 * Wrapper around vTaskNotifyGiveFromISR with proper
 * xHigherPriorityTaskWoken handling and portYIELD_FROM_ISR.
 * Must only be called from ISR context.
 */
void CLITask_NotifyFromISR(void);

/**
 * @brief  Parse a command string into a CLICommand_t.
 *
 * Pure function — no side effects.
 *
 * @param cmdBuffer  Null-terminated command string.
 * @return CLICommand_t  Parsed command with type and arguments.
 */
CLICommand_t CLI_ParseCommand(const char *cmdBuffer);

#endif /* CLI_TASK_H */
