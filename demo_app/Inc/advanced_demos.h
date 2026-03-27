/**
 * @file    advanced_demos.h
 * @brief   Advanced FreeRTOS demo declarations and demo ID definitions.
 *
 * Provides the central dispatcher prototype and demo ID macros for
 * the 14 advanced FreeRTOS feature demos invoked via the CLI
 * `demo <N>` command.
 */

#ifndef ADVANCED_DEMOS_H
#define ADVANCED_DEMOS_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "stream_buffer.h"
#include "message_buffer.h"
#include "semphr.h"
#include "timers.h"
#include "queue.h"

/* ── Demo IDs matching CLI "demo <N>" argument ─────────────────────── */
#define DEMO_EVENT_GROUPS           1
#define DEMO_STREAM_BUFFERS         2
#define DEMO_MESSAGE_BUFFERS        3
#define DEMO_CRITICAL_SECTIONS      4
#define DEMO_STATIC_ALLOCATION      5
#define DEMO_ONESHOT_TIMER          6
#define DEMO_RECURSIVE_MUTEX        7
#define DEMO_QUEUE_SETS             8
#define DEMO_TASK_DELETE            9
#define DEMO_TASK_SUSPEND_RESUME   10
#define DEMO_QUEUE_SEND_TO_FRONT   11
#define DEMO_QUEUE_PEEK            12
#define DEMO_STACK_HIGH_WATER_MARK 13
#define DEMO_DEFERRED_ISR          14

/**
 * @brief  Run an advanced demo by ID.
 * @param  demoId  Demo number (1–14), matches CLI arg1.
 *
 * Preconditions:
 *   - Scheduler is running
 *   - UART mutex is available via SharedResources_GetUartMutex()
 *
 * Postconditions:
 *   - Demo runs to completion, prints results over UART
 *   - All demo-local FreeRTOS objects are cleaned up
 *   - Returns to caller (non-blocking from CLI perspective)
 */
void AdvancedDemo_Run(uint8_t demoId);

#endif /* ADVANCED_DEMOS_H */
