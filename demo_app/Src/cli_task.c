/**
 * @file    cli_task.c
 * @brief   CLI task implementation.
 *
 * Provides a UART-based command-line interface for runtime interaction.
 * Wakes on UART RX interrupt notification, parses the received command,
 * and executes the corresponding action (status, stats, priority change,
 * demo scenario, help, or unknown command response).
 */

#include "cli_task.h"
#include "app_config.h"
#include "shared_resources.h"
#include "sensor_task.h"
#include "processing_task.h"
#include "logger_task.h"
#include "stats_task.h"
#include "advanced_demos.h"
#include "main.h"

#include <stdio.h>
#include <string.h>

/* ── Extern HAL handles ────────────────────────────────────────────── */

/* ── Constants ─────────────────────────────────────────────────────── */
#define CLI_MAX_CMD_LENGTH  64

/* ── Static state ──────────────────────────────────────────────────── */
static TaskHandle_t cliTaskHandle = NULL;
static uint8_t      rxByte;
static char         cmdBuffer[CLI_MAX_CMD_LENGTH];

/* ── Pure command parser ───────────────────────────────────────────── */

CLICommand_t CLI_ParseCommand(const char *cmdBuffer)
{
    CLICommand_t cmd = { .type = CLI_CMD_UNKNOWN, .arg1 = 0, .arg2 = 0 };

    if (cmdBuffer == NULL)
    {
        return cmd;
    }

    if (strncmp(cmdBuffer, "status", 6) == 0)
    {
        cmd.type = CLI_CMD_STATUS;
    }
    else if (strncmp(cmdBuffer, "stats", 5) == 0)
    {
        cmd.type = CLI_CMD_STATS;
    }
    else if (strncmp(cmdBuffer, "priority", 8) == 0)
    {
        cmd.type = CLI_CMD_PRIORITY;
        sscanf(cmdBuffer + 9, "%hhu %hhu", &cmd.arg1, &cmd.arg2);
    }
    else if (strncmp(cmdBuffer, "demo", 4) == 0)
    {
        cmd.type = CLI_CMD_DEMO;
        sscanf(cmdBuffer + 5, "%hhu", &cmd.arg1);
    }
    else if (strncmp(cmdBuffer, "help", 4) == 0)
    {
        cmd.type = CLI_CMD_HELP;
    }

    return cmd;
}

/* ── Public API ────────────────────────────────────────────────────── */

void CLITask_Init(void)
{
    BaseType_t result = xTaskCreate(
        CLITask_Entry,
        "CLI",
        CLI_TASK_STACK_SIZE,
        NULL,
        TASK_PRIORITY_LOW,
        &cliTaskHandle);
    configASSERT(result == pdPASS);
}

void CLITask_Entry(void *pvParameters)
{
    (void)pvParameters;

    char outBuf[512];
    uint8_t cmdIndex = 0;

    /* Start first UART receive (interrupt-driven, one byte at a time) */
    int ret = HAL_UART_Receive_IT(SharedResources_get_uart(), &rxByte, 1);
    configASSERT(ret == HAL_OK);
    for (;;)
    {
        /* Block until notified by UART RX ISR */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        /* Accumulate received byte into command buffer */
        if (rxByte == '\r' || rxByte == '\n')
        {
            if (cmdIndex > 0)
            {
                cmdBuffer[cmdIndex] = '\0';
                cmdIndex = 0;

                /* Parse and execute the command */
                CLICommand_t cmd = CLI_ParseCommand(cmdBuffer);

                switch (cmd.type)
                {
                case CLI_CMD_STATUS:
                    if (xSemaphoreTake(SharedResources_GetUartMutex(),
                                       pdMS_TO_TICKS(500)) == pdPASS)
                    {
                        int len = snprintf(outBuf, sizeof(outBuf),
                            "[%lu] Status: tasks=%lu, heap=%lu\r\n",
                            (unsigned long)xTaskGetTickCount(),
                            (unsigned long)uxTaskGetNumberOfTasks(),
                            (unsigned long)xPortGetFreeHeapSize());

                        UBaseType_t count = uxTaskGetNumberOfTasks();
                        TaskStatus_t *tasks = pvPortMalloc(count * sizeof(TaskStatus_t));

                        uint32_t totalRunTime;
                        count = uxTaskGetSystemState(tasks, count, &totalRunTime);
                        for (UBaseType_t i = 0; i < count; i++)
                        {
                            len += snprintf(outBuf+len, sizeof(outBuf),"%-16s state:%d prio:%lu stack:%lu\r\n",
                                tasks[i].pcTaskName,
                                tasks[i].eCurrentState,
                                tasks[i].uxCurrentPriority,
                                tasks[i].usStackHighWaterMark);
                        }
                        vPortFree(tasks);

                        HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)outBuf,
                                          (uint16_t)len, HAL_MAX_DELAY);

                        xSemaphoreGive(SharedResources_GetUartMutex());
                    }
                    break;

                case CLI_CMD_STATS:
                    xTaskNotifyGive(StatsTask_GetHandle());
                    break;

                case CLI_CMD_PRIORITY:
                    if (cmd.arg2 >= configMAX_PRIORITIES)
                    {
                        if (xSemaphoreTake(SharedResources_GetUartMutex(),
                                           pdMS_TO_TICKS(500)) == pdPASS)
                        {
                            int len = snprintf(outBuf, sizeof(outBuf),
                                "Error: priority must be < %lu\r\n",
                                (unsigned long)configMAX_PRIORITIES);
                            HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)outBuf,
                                              (uint16_t)len, HAL_MAX_DELAY);
                            xSemaphoreGive(SharedResources_GetUartMutex());
                        }
                    }
                    else
                    {
                        TaskHandle_t target = NULL;
                        switch (cmd.arg1)
                        {
                        case 0: target = SensorTask_GetHandle();     break;
                        case 1: target = ProcessingTask_GetHandle(); break;
                        case 2: target = LoggerTask_GetHandle();     break;
                        default: break;
                        }

                        if (target != NULL)
                        {
                            vTaskPrioritySet(target, (UBaseType_t)cmd.arg2);

                            if (xSemaphoreTake(SharedResources_GetUartMutex(),
                                               pdMS_TO_TICKS(500)) == pdPASS)
                            {
                                int len = snprintf(outBuf, sizeof(outBuf),
                                    "Priority set: task %u -> %u\r\n",
                                    cmd.arg1, cmd.arg2);
                                HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)outBuf,
                                                  (uint16_t)len, HAL_MAX_DELAY);
                                xSemaphoreGive(SharedResources_GetUartMutex());
                            }
                        }
                        else
                        {
                            if (xSemaphoreTake(SharedResources_GetUartMutex(),
                                               pdMS_TO_TICKS(500)) == pdPASS)
                            {
                                int len = snprintf(outBuf, sizeof(outBuf),
                                    "Error: unknown task ID %u\r\n",
                                    cmd.arg1);
                                HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)outBuf,
                                                  (uint16_t)len, HAL_MAX_DELAY);
                                xSemaphoreGive(SharedResources_GetUartMutex());
                            }
                        }
                    }
                    break;

                case CLI_CMD_DEMO:
                    AdvancedDemo_Run(cmd.arg1);
                    break;

                case CLI_CMD_HELP:
                    if (xSemaphoreTake(SharedResources_GetUartMutex(),
                                       pdMS_TO_TICKS(500)) == pdPASS)
                    {
                        const char *helpText =
                            "Commands:\r\n"
                            "  status             - Show system status\r\n"
                            "  stats              - Trigger stats report\r\n"
                            "  priority <id> <p>  - Set task priority\r\n"
                            "  demo <1-14>        - Run advanced demo:\r\n"
                            "    1  Event Groups       8  Queue Sets\r\n"
                            "    2  Stream Buffers     9  Task Delete\r\n"
                            "    3  Message Buffers   10  Suspend/Resume\r\n"
                            "    4  Critical Sections 11  Queue SendToFront\r\n"
                            "    5  Static Allocation 12  Queue Peek\r\n"
                            "    6  One-Shot Timer    13  Stack High Water Mark\r\n"
                            "    7  Recursive Mutex   14  Deferred ISR\r\n"
                            "  help               - Show this help\r\n";
                        HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)helpText,
                                          (uint16_t)strlen(helpText),
                                          HAL_MAX_DELAY);
                        xSemaphoreGive(SharedResources_GetUartMutex());
                    }
                    break;

                case CLI_CMD_UNKNOWN:
                default:
                    if (xSemaphoreTake(SharedResources_GetUartMutex(),
                                       pdMS_TO_TICKS(500)) == pdPASS)
                    {
                        int len = snprintf(outBuf, sizeof(outBuf),
                            "Unknown command. Type 'help' for usage.\r\n");
                        HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)outBuf,
                                          (uint16_t)len, HAL_MAX_DELAY);
                        xSemaphoreGive(SharedResources_GetUartMutex());
                    }
                    break;
                }
            }
        }
        else if (cmdIndex < CLI_MAX_CMD_LENGTH - 1)
        {
            cmdBuffer[cmdIndex++] = (char)rxByte;
        }

        /* Re-arm UART receive for next byte */
        HAL_UART_Receive_IT(SharedResources_get_uart(), &rxByte, 1);
    }
}

TaskHandle_t CLITask_GetHandle(void)
{
    return cliTaskHandle;
}

void CLITask_NotifyFromISR(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    vTaskNotifyGiveFromISR(cliTaskHandle, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/**
 * @brief  UART RX complete callback (called from HAL IRQ handler).
 *
 * Notifies the CLI task that a byte has been received so it can
 * wake from its blocking wait and process the input.
 *
 * @param huart  Pointer to the UART handle that triggered the callback.
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == SharedResources_get_uart())
    {
        CLITask_NotifyFromISR();
    }
}
