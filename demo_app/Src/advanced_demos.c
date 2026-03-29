/**
 * @file    advanced_demos.c
 * @brief   Advanced FreeRTOS demo implementations and dispatcher.
 *
 * Contains 14 self-contained demo functions demonstrating advanced
 * FreeRTOS features.  Each demo creates its own objects, runs the
 * scenario, prints results via mutex-protected UART, and cleans up.
 * Invoked from the CLI task via AdvancedDemo_Run(demoId).
 */

#include "advanced_demos.h"
#include "app_config.h"
#include "shared_resources.h"
#include "sensor_task.h"
#include "processing_task.h"
#include "logger_task.h"
#include "cli_task.h"
#include "stats_task.h"
#include "led_task.h"
#include "main.h"

#include <stdio.h>
#include <string.h>
#include <stddef.h>

/* ── Extern HAL handles ────────────────────────────────────────────── */

/* ── Forward declarations — Demos 1–7 (this file) ─────────────────── */
static void Demo_EventGroups(void);
static void Demo_StreamBuffers(void);
static void Demo_MessageBuffers(void);
static void Demo_CriticalSections(void);
static void Demo_StaticAllocation(void);
static void Demo_OneShotTimer(void);
static void Demo_RecursiveMutex(void);

/* ── Forward declarations — Demos 8–14 (added in Task 8) ──────────── */
static void Demo_QueueSets(void);
static void Demo_TaskDelete(void);
static void Demo_TaskSuspendResume(void);
static void Demo_QueueSendToFront(void);
static void Demo_QueuePeek(void);
static void Demo_StackHighWaterMark(void);
static void Demo_DeferredISR(void);

/* ── Helper: mutex-protected UART print ────────────────────────────── */
static void DemoPrint(const char *msg)
{
    if (xSemaphoreTake(SharedResources_GetUartMutex(), pdMS_TO_TICKS(500)) == pdPASS)
    {
        HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)msg,
                          (uint16_t)strlen(msg), HAL_MAX_DELAY);
        xSemaphoreGive(SharedResources_GetUartMutex());
    }
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Dispatcher
 * ═══════════════════════════════════════════════════════════════════════ */

void AdvancedDemo_Run(uint8_t demoId)
{
    switch (demoId)
    {
        case DEMO_EVENT_GROUPS:           Demo_EventGroups();          break;
        case DEMO_STREAM_BUFFERS:         Demo_StreamBuffers();        break;
        case DEMO_MESSAGE_BUFFERS:        Demo_MessageBuffers();       break;
        case DEMO_CRITICAL_SECTIONS:      Demo_CriticalSections();     break;
        case DEMO_STATIC_ALLOCATION:      Demo_StaticAllocation();     break;
        case DEMO_ONESHOT_TIMER:          Demo_OneShotTimer();         break;
        case DEMO_RECURSIVE_MUTEX:        Demo_RecursiveMutex();       break;
        case DEMO_QUEUE_SETS:             Demo_QueueSets();            break;
        case DEMO_TASK_DELETE:            Demo_TaskDelete();           break;
        case DEMO_TASK_SUSPEND_RESUME:    Demo_TaskSuspendResume();    break;
        case DEMO_QUEUE_SEND_TO_FRONT:    Demo_QueueSendToFront();     break;
        case DEMO_QUEUE_PEEK:             Demo_QueuePeek();            break;
        case DEMO_STACK_HIGH_WATER_MARK:  Demo_StackHighWaterMark();   break;
        case DEMO_DEFERRED_ISR:           Demo_DeferredISR();          break;
        default:
        {
            char buf[64];
            int len = snprintf(buf, sizeof(buf),
                "Unknown demo ID %u. Use 1-14.\r\n", demoId);
            (void)len;
            DemoPrint(buf);
            break;
        }
    }
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 1: Event Groups
 * ═══════════════════════════════════════════════════════════════════════ */

#define EVT_SENSOR_READY  (1 << 0)
#define EVT_CONFIG_READY  (1 << 1)
#define EVT_ALL_READY     (EVT_SENSOR_READY | EVT_CONFIG_READY)

static void SensorProducer(void *pv)
{
    vTaskDelay(pdMS_TO_TICKS(200));
    DemoPrint("[EventGroup] Sensor producer: setting SENSOR_READY bit\r\n");
    xEventGroupSetBits((EventGroupHandle_t)pv, EVT_SENSOR_READY);
    vTaskDelete(NULL);
}

static void ConfigProducer(void *pv)
{
    vTaskDelay(pdMS_TO_TICKS(400));
    DemoPrint("[EventGroup] Config producer: setting CONFIG_READY bit\r\n");
    xEventGroupSetBits((EventGroupHandle_t)pv, EVT_CONFIG_READY);
    vTaskDelete(NULL);
}

static void EventConsumer(void *pv)
{
    EventBits_t bits = xEventGroupWaitBits(
        (EventGroupHandle_t)pv,
        EVT_ALL_READY,
        pdTRUE,   /* xClearOnExit */
        pdTRUE,   /* xWaitForAllBits */
        pdMS_TO_TICKS(5000));

    if ((bits & EVT_ALL_READY) == EVT_ALL_READY)
    {
        DemoPrint("[EventGroup] Consumer: both events received"
                  " — processing started\r\n");
    }
    else
    {
        DemoPrint("[EventGroup] Consumer: timeout waiting for events\r\n");
    }

    /* Notify the parent that we are done */
    TaskHandle_t parent = (TaskHandle_t)pvTaskGetThreadLocalStoragePointer(
        NULL, 0);
    if (parent != NULL)
    {
        xTaskNotifyGive(parent);
    }
    vTaskDelete(NULL);
}

static void Demo_EventGroups(void)
{
    DemoPrint("\r\n=== Demo 1: Event Groups ===\r\n");

    EventGroupHandle_t xEvents = xEventGroupCreate();
    configASSERT(xEvents != NULL);

    /* Create consumer first so it's waiting when producers fire */
    TaskHandle_t xConsumer;
    BaseType_t res = xTaskCreate(EventConsumer, "EvtCons",
        ADVANCED_DEMO_TASK_STACK_SIZE, (void *)xEvents,
        TASK_PRIORITY_LOW, &xConsumer);
    configASSERT(res == pdPASS);

    /* Store parent handle in consumer's thread-local storage */
    vTaskSetThreadLocalStoragePointer(xConsumer, 0,
        (void *)xTaskGetCurrentTaskHandle());

    TaskHandle_t xSensor;
    res = xTaskCreate(SensorProducer, "EvtSens",
        ADVANCED_DEMO_TASK_STACK_SIZE, (void *)xEvents,
        TASK_PRIORITY_LOW, &xSensor);
    configASSERT(res == pdPASS);

    TaskHandle_t xConfig;
    res = xTaskCreate(ConfigProducer, "EvtCfg",
        ADVANCED_DEMO_TASK_STACK_SIZE, (void *)xEvents,
        TASK_PRIORITY_LOW, &xConfig);
    configASSERT(res == pdPASS);

    /* Wait for consumer to signal completion */
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(6000));

    /* Small delay to let self-deleting tasks finish */
    vTaskDelay(pdMS_TO_TICKS(100));

    vEventGroupDelete(xEvents);
    DemoPrint("[EventGroup] Demo complete — resources cleaned up\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 2: Stream Buffers
 * ═══════════════════════════════════════════════════════════════════════ */

typedef struct {
    StreamBufferHandle_t xStream;
    TaskHandle_t         parent;
} StreamDemoCtx_t;

static void StreamProducer(void *pv)
{
    StreamDemoCtx_t *ctx = (StreamDemoCtx_t *)pv;
    uint8_t data[10];
    char buf[80];

    for (int i = 0; i < 5; i++)
    {
        memset(data, 'A' + i, sizeof(data));
        size_t sent = xStreamBufferSend(ctx->xStream, data, sizeof(data),
                                        pdMS_TO_TICKS(100));
        int len = snprintf(buf, sizeof(buf),
            "[StreamBuf] Producer: sent %u bytes (char '%c')\r\n",
            (unsigned)sent, (char)('A' + i));
        (void)len;
        DemoPrint(buf);
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    vTaskDelete(NULL);
}

static void StreamConsumer(void *pv)
{
    StreamDemoCtx_t *ctx = (StreamDemoCtx_t *)pv;
    uint8_t rxBuf[20];
    size_t totalReceived = 0;
    char buf[80];

    while (totalReceived < 50)
    {
        size_t got = xStreamBufferReceive(ctx->xStream, rxBuf, sizeof(rxBuf),
                                          pdMS_TO_TICKS(1000));
        if (got == 0)
        {
            break;  /* Timeout */
        }
        totalReceived += got;
        int len = snprintf(buf, sizeof(buf),
            "[StreamBuf] Consumer: received %u bytes (total %u)\r\n",
            (unsigned)got, (unsigned)totalReceived);
        (void)len;
        DemoPrint(buf);
    }

    int len = snprintf(buf, sizeof(buf),
        "[StreamBuf] Total received: %u bytes (expected 50) %s\r\n",
        (unsigned)totalReceived,
        (totalReceived == 50) ? "OK" : "MISMATCH");
    (void)len;
    DemoPrint(buf);

    xTaskNotifyGive(ctx->parent);
    vTaskDelete(NULL);
}

static void Demo_StreamBuffers(void)
{
    DemoPrint("\r\n=== Demo 2: Stream Buffers ===\r\n");

    StreamBufferHandle_t xStream = xStreamBufferCreate(
        STREAM_BUF_SIZE, STREAM_TRIGGER_LVL);
    configASSERT(xStream != NULL);

    static StreamDemoCtx_t ctx;
    ctx.xStream = xStream;
    ctx.parent  = xTaskGetCurrentTaskHandle();

    TaskHandle_t xProd, xCons;
    BaseType_t res;

    res = xTaskCreate(StreamConsumer, "StrmCons",
        ADVANCED_DEMO_TASK_STACK_SIZE, &ctx,
        TASK_PRIORITY_LOW, &xCons);
    configASSERT(res == pdPASS);

    res = xTaskCreate(StreamProducer, "StrmProd",
        ADVANCED_DEMO_TASK_STACK_SIZE, &ctx,
        TASK_PRIORITY_LOW, &xProd);
    configASSERT(res == pdPASS);

    /* Wait for consumer to finish */
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10000));
    vTaskDelay(pdMS_TO_TICKS(100));

    vStreamBufferDelete(xStream);
    DemoPrint("[StreamBuf] Demo complete — resources cleaned up\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 3: Message Buffers
 * ═══════════════════════════════════════════════════════════════════════ */

typedef struct {
    uint8_t  msgId;
    uint8_t  priority;
    uint16_t payloadLen;
    uint8_t  payload[28];
} DemoMessage_t;

typedef struct {
    MessageBufferHandle_t xMsgBuf;
    TaskHandle_t          parent;
} MsgDemoCtx_t;

static void MsgProducer(void *pv)
{
    MsgDemoCtx_t *ctx = (MsgDemoCtx_t *)pv;
    char buf[80];

    for (uint8_t i = 0; i < 5; i++)
    {
        DemoMessage_t msg;
        msg.msgId      = i;
        msg.priority   = i % 3;
        msg.payloadLen = (uint16_t)(4 + (i * 4));  /* 4, 8, 12, 16, 20 */
        memset(msg.payload, 'A' + i, msg.payloadLen);

        size_t totalSize = offsetof(DemoMessage_t, payload) + msg.payloadLen;
        xMessageBufferSend(ctx->xMsgBuf, &msg, totalSize,
                           pdMS_TO_TICKS(100));

        int len = snprintf(buf, sizeof(buf),
            "[MsgBuf] Producer: sent msg %u (priority=%u, len=%u)\r\n",
            msg.msgId, msg.priority, msg.payloadLen);
        (void)len;
        DemoPrint(buf);
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    vTaskDelete(NULL);
}

static void MsgConsumer(void *pv)
{
    MsgDemoCtx_t *ctx = (MsgDemoCtx_t *)pv;
    DemoMessage_t rxMsg;
    char buf[80];

    for (uint8_t i = 0; i < 5; i++)
    {
        size_t got = xMessageBufferReceive(ctx->xMsgBuf, &rxMsg,
            sizeof(rxMsg), pdMS_TO_TICKS(2000));

        if (got > 0)
        {
            int len = snprintf(buf, sizeof(buf),
                "[MsgBuf] Consumer: msg %u (priority=%u, len=%u) %s\r\n",
                rxMsg.msgId, rxMsg.priority, rxMsg.payloadLen,
                (rxMsg.msgId == i) ? "OK" : "SEQ MISMATCH");
            (void)len;
            DemoPrint(buf);
        }
        else
        {
            DemoPrint("[MsgBuf] Consumer: timeout receiving message\r\n");
        }
    }

    xTaskNotifyGive(ctx->parent);
    vTaskDelete(NULL);
}

static void Demo_MessageBuffers(void)
{
    DemoPrint("\r\n=== Demo 3: Message Buffers ===\r\n");

    MessageBufferHandle_t xMsgBuf = xMessageBufferCreate(MSG_BUF_SIZE);
    configASSERT(xMsgBuf != NULL);

    static MsgDemoCtx_t ctx;
    ctx.xMsgBuf = xMsgBuf;
    ctx.parent  = xTaskGetCurrentTaskHandle();

    TaskHandle_t xProd, xCons;
    BaseType_t res;

    res = xTaskCreate(MsgConsumer, "MsgCons",
        ADVANCED_DEMO_TASK_STACK_SIZE, &ctx,
        TASK_PRIORITY_LOW, &xCons);
    configASSERT(res == pdPASS);

    res = xTaskCreate(MsgProducer, "MsgProd",
        ADVANCED_DEMO_TASK_STACK_SIZE, &ctx,
        TASK_PRIORITY_LOW, &xProd);
    configASSERT(res == pdPASS);

    /* Wait for consumer to finish */
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(15000));
    vTaskDelay(pdMS_TO_TICKS(100));

    vMessageBufferDelete(xMsgBuf);
    DemoPrint("[MsgBuf] Demo complete — resources cleaned up\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 4: Critical Sections
 * ═══════════════════════════════════════════════════════════════════════ */

static volatile uint32_t sharedCounter = 0;

static void CriticalIncrementer(void *pv)
{
    for (uint32_t i = 0; i < 1000; i++)
    {
        taskENTER_CRITICAL();
        sharedCounter++;
        taskEXIT_CRITICAL();
    }

    /* Notify parent that this task is done */
    TaskHandle_t parent = (TaskHandle_t)pv;
    xTaskNotifyGive(parent);
    vTaskDelete(NULL);
}

static void Demo_CriticalSections(void)
{
    DemoPrint("\r\n=== Demo 4: Critical Sections ===\r\n");
    DemoPrint("[CriticalSection] Starting 2 tasks,"
              " each incrementing 1000 times...\r\n");

    sharedCounter = 0;
    TaskHandle_t parent = xTaskGetCurrentTaskHandle();

    TaskHandle_t xInc1, xInc2;
    BaseType_t res;

    res = xTaskCreate(CriticalIncrementer, "CritInc1",
        ADVANCED_DEMO_TASK_STACK_SIZE, (void *)parent,
        TASK_PRIORITY_LOW, &xInc1);
    configASSERT(res == pdPASS);

    res = xTaskCreate(CriticalIncrementer, "CritInc2",
        ADVANCED_DEMO_TASK_STACK_SIZE, (void *)parent,
        TASK_PRIORITY_LOW, &xInc2);
    configASSERT(res == pdPASS);

    /* Wait for both tasks to complete */
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5000));
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5000));

    vTaskDelay(pdMS_TO_TICKS(100));

    char buf[80];
    int len = snprintf(buf, sizeof(buf),
        "[CriticalSection] Final counter = %lu (expected 2000) %s\r\n",
        (unsigned long)sharedCounter,
        (sharedCounter == 2000) ? "OK" : "FAIL");
    (void)len;
    DemoPrint(buf);
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 5: Static Allocation
 * ═══════════════════════════════════════════════════════════════════════ */

#define STATIC_TASK_STACK_SIZE  256
#define STATIC_QUEUE_LENGTH     5
#define STATIC_QUEUE_ITEM_SIZE  sizeof(uint32_t)

static StackType_t       staticTaskStack[STATIC_TASK_STACK_SIZE];
static StaticTask_t      staticTaskTCB;
static uint8_t           staticQueueStorage[STATIC_QUEUE_LENGTH * STATIC_QUEUE_ITEM_SIZE];
static StaticQueue_t     staticQueueStruct;
static StaticSemaphore_t staticMutexStruct;
static StaticTimer_t     staticTimerStruct;

static void StaticDemoTask(void *pv)
{
    DemoPrint("[StaticAlloc] Static task running\r\n");
    xTaskNotifyGive((TaskHandle_t)pv);

    /* Wait to be deleted by parent */
    vTaskSuspend(NULL);
}

static void StaticTimerCallback(TimerHandle_t xTimer)
{
    (void)xTimer;
    /* No-op for demo — just proves the timer was created */
}

static void Demo_StaticAllocation(void)
{
    DemoPrint("\r\n=== Demo 5: Static Allocation ===\r\n");

    size_t heapBefore = xPortGetFreeHeapSize();
    char buf[80];
    int len = snprintf(buf, sizeof(buf),
        "[StaticAlloc] Heap before: %u bytes\r\n", (unsigned)heapBefore);
    (void)len;
    DemoPrint(buf);

    /* Create static task */
    TaskHandle_t xStaticTask = xTaskCreateStatic(
        StaticDemoTask,
        "StaticDemo",
        STATIC_TASK_STACK_SIZE,
        (void *)xTaskGetCurrentTaskHandle(),
        TASK_PRIORITY_LOW,
        staticTaskStack,
        &staticTaskTCB);
    configASSERT(xStaticTask != NULL);

    /* Create static queue */
    QueueHandle_t xStaticQueue = xQueueCreateStatic(
        STATIC_QUEUE_LENGTH,
        STATIC_QUEUE_ITEM_SIZE,
        staticQueueStorage,
        &staticQueueStruct);
    configASSERT(xStaticQueue != NULL);

    /* Create static mutex */
    SemaphoreHandle_t xStaticMutex = xSemaphoreCreateMutexStatic(
        &staticMutexStruct);
    configASSERT(xStaticMutex != NULL);

    /* Create static timer (one-shot) */
    TimerHandle_t xStaticTimer = xTimerCreateStatic(
        "StaticTmr",
        pdMS_TO_TICKS(500),
        pdFALSE,
        NULL,
        StaticTimerCallback,
        &staticTimerStruct);
    configASSERT(xStaticTimer != NULL);

    /* Wait for static task to run */
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2000));

    size_t heapAfter = xPortGetFreeHeapSize();
    len = snprintf(buf, sizeof(buf),
        "[StaticAlloc] Heap after: %u bytes (zero heap used) %s\r\n",
        (unsigned)heapAfter,
        (heapBefore == heapAfter) ? "OK" : "HEAP USED");
    DemoPrint(buf);

    DemoPrint("[StaticAlloc] Created: task, queue, mutex, timer"
              " — all static\r\n");

    /* Test the static queue */
    uint32_t txVal = 42;
    uint32_t rxVal = 0;
    xQueueSend(xStaticQueue, &txVal, 0);
    xQueueReceive(xStaticQueue, &rxVal, 0);
    len = snprintf(buf, sizeof(buf),
        "[StaticAlloc] Queue test: sent %lu, received %lu %s\r\n",
        (unsigned long)txVal, (unsigned long)rxVal,
        (txVal == rxVal) ? "OK" : "FAIL");
    DemoPrint(buf);

    /* Clean up: delete the static task (static objects live in .bss) */
    vTaskDelete(xStaticTask);
    vTaskDelay(pdMS_TO_TICKS(100));

    DemoPrint("[StaticAlloc] Demo complete\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 6: One-Shot Timer
 * ═══════════════════════════════════════════════════════════════════════ */

static volatile BaseType_t timerFired = pdFALSE;

static void OneShotCallback(TimerHandle_t xTimer)
{
    timerFired = pdTRUE;

    /* Notify the waiting task */
    TaskHandle_t waitingTask = (TaskHandle_t)pvTimerGetTimerID(xTimer);
    if (waitingTask != NULL)
    {
        xTaskNotifyGive(waitingTask);
    }
}

static void Demo_OneShotTimer(void)
{
    DemoPrint("\r\n=== Demo 6: One-Shot Timer ===\r\n");

    timerFired = pdFALSE;

    TimerHandle_t xOneShot = xTimerCreate(
        "Debounce",
        pdMS_TO_TICKS(300),
        pdFALSE,   /* One-shot (NOT auto-reload) */
        (void *)xTaskGetCurrentTaskHandle(),
        OneShotCallback);
    configASSERT(xOneShot != NULL);

    /* Start the timer — simulates first button press */
    xTimerStart(xOneShot, portMAX_DELAY);
    DemoPrint("[OneShotTimer] Timer started (300ms debounce)\r\n");

    vTaskDelay(pdMS_TO_TICKS(100));
    {
        char buf[80];
        int len = snprintf(buf, sizeof(buf),
            "[OneShotTimer] After 100ms: fired=%s (expected: no)\r\n",
            (timerFired == pdTRUE) ? "yes" : "no");
        (void)len;
        DemoPrint(buf);
    }

    /* Simulate bounce — reset the timer */
    xTimerReset(xOneShot, portMAX_DELAY);
    DemoPrint("[OneShotTimer] Timer reset (bounce detected)\r\n");

    vTaskDelay(pdMS_TO_TICKS(100));
    {
        char buf[80];
        int len = snprintf(buf, sizeof(buf),
            "[OneShotTimer] After another 100ms: fired=%s"
            " (expected: no)\r\n",
            (timerFired == pdTRUE) ? "yes" : "no");
        (void)len;
        DemoPrint(buf);
    }

    /* Now let it expire — wait for notification */
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(500));

    {
        char buf[80];
        int len = snprintf(buf, sizeof(buf),
            "[OneShotTimer] After expiry: fired=%s (expected: yes)\r\n",
            (timerFired == pdTRUE) ? "yes" : "no");
        (void)len;
        DemoPrint(buf);
    }

    xTimerDelete(xOneShot, portMAX_DELAY);
    DemoPrint("[OneShotTimer] Debounce confirmed after 300ms"
              " stable period\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 7: Recursive Mutex
 * ═══════════════════════════════════════════════════════════════════════ */

static SemaphoreHandle_t xRecMutex = NULL;

static void LowLevelOperation(void)
{
    /* Nested take — same task already holds the mutex */
    xSemaphoreTakeRecursive(xRecMutex, portMAX_DELAY);
    DemoPrint("[RecMutex] LowLevelOperation: acquired (nested)\r\n");

    /* Simulate critical work */
    vTaskDelay(pdMS_TO_TICKS(50));

    xSemaphoreGiveRecursive(xRecMutex);
    DemoPrint("[RecMutex] LowLevelOperation: released\r\n");
}

static void HighLevelOperation(void)
{
    xSemaphoreTakeRecursive(xRecMutex, portMAX_DELAY);
    DemoPrint("[RecMutex] HighLevelOperation: acquired\r\n");

    /* Call nested function that also takes the mutex */
    LowLevelOperation();

    xSemaphoreGiveRecursive(xRecMutex);
    DemoPrint("[RecMutex] HighLevelOperation: released\r\n");
}

static void RecMutexTaskA(void *pv)
{
    DemoPrint("[RecMutex] Task A: starting nested lock sequence\r\n");
    HighLevelOperation();
    DemoPrint("[RecMutex] Task A: nested locking succeeded\r\n");

    xTaskNotifyGive((TaskHandle_t)pv);
    vTaskDelete(NULL);
}

static void RecMutexTaskB(void *pv)
{
    /* Small delay so Task A acquires first */
    vTaskDelay(pdMS_TO_TICKS(10));

    DemoPrint("[RecMutex] Task B: waiting for mutex...\r\n");
    xSemaphoreTakeRecursive(xRecMutex, portMAX_DELAY);
    DemoPrint("[RecMutex] Task B: acquired mutex after A released\r\n");

    xSemaphoreGiveRecursive(xRecMutex);
    DemoPrint("[RecMutex] Task B: released mutex\r\n");

    xTaskNotifyGive((TaskHandle_t)pv);
    vTaskDelete(NULL);
}

static void Demo_RecursiveMutex(void)
{
    DemoPrint("\r\n=== Demo 7: Recursive Mutex ===\r\n");

    xRecMutex = xSemaphoreCreateRecursiveMutex();
    configASSERT(xRecMutex != NULL);

    TaskHandle_t parent = xTaskGetCurrentTaskHandle();

    TaskHandle_t xTaskA, xTaskB;
    BaseType_t res;

    res = xTaskCreate(RecMutexTaskA, "RecA",
        ADVANCED_DEMO_TASK_STACK_SIZE, (void *)parent,
        TASK_PRIORITY_LOW, &xTaskA);
    configASSERT(res == pdPASS);

    res = xTaskCreate(RecMutexTaskB, "RecB",
        ADVANCED_DEMO_TASK_STACK_SIZE, (void *)parent,
        TASK_PRIORITY_LOW, &xTaskB);
    configASSERT(res == pdPASS);

    /* Wait for both tasks to complete */
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5000));
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5000));

    vTaskDelay(pdMS_TO_TICKS(100));

    vSemaphoreDelete(xRecMutex);
    xRecMutex = NULL;

    DemoPrint("[RecMutex] Recursive mutex: nested locking succeeded\r\n");
    DemoPrint("[RecMutex] Demo complete — resources cleaned up\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demos 8–14: Stubs (implemented in Task 8)
 * ═══════════════════════════════════════════════════════════════════════ */

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 8: Queue Sets
 * ═══════════════════════════════════════════════════════════════════════ */

#define QSET_QUEUE_LEN  5

typedef struct {
    QueueHandle_t      xTempQueue;
    QueueHandle_t      xPressQueue;
    SemaphoreHandle_t  xAlarmSem;
    QueueSetHandle_t   xQueueSet;
    TaskHandle_t       parent;
} QueueSetDemoCtx_t;

static void TempProducer(void *pv)
{
    QueueSetDemoCtx_t *ctx = (QueueSetDemoCtx_t *)pv;
    float temp = 25.0f;
    char buf[80];

    for (int i = 0; i < 3; i++)
    {
        xQueueSend(ctx->xTempQueue, &temp, portMAX_DELAY);
        int len = snprintf(buf, sizeof(buf),
            "[QueueSet] TempProducer: sent %.1f\r\n", (double)temp);
        (void)len;
        DemoPrint(buf);
        temp += 1.0f;
        vTaskDelay(pdMS_TO_TICKS(200));
    }

    vTaskDelete(NULL);
}

static void PressProducer(void *pv)
{
    QueueSetDemoCtx_t *ctx = (QueueSetDemoCtx_t *)pv;
    float press = 1013.0f;
    char buf[80];

    for (int i = 0; i < 2; i++)
    {
        xQueueSend(ctx->xPressQueue, &press, portMAX_DELAY);
        int len = snprintf(buf, sizeof(buf), "[QueueSet] PressProducer: sent %.1f\r\n", (double)press);
        (void)len;
        DemoPrint(buf);
        press += 5.0f;
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    xSemaphoreGive(ctx->xAlarmSem);
    DemoPrint("[QueueSet] PressProducer: alarm triggered\r\n");
    vTaskDelete(NULL);
}

static void QueueSetConsumer(void *pv)
{
    QueueSetDemoCtx_t *ctx = (QueueSetDemoCtx_t *)pv;
    char buf[80];

    for (int i = 0; i < 6; i++)  /* 3 temp + 2 press + 1 sem */
    {
        QueueSetMemberHandle_t xActiveMember =
            xQueueSelectFromSet(ctx->xQueueSet, pdMS_TO_TICKS(5000));

        if (xActiveMember == (QueueSetMemberHandle_t)ctx->xTempQueue)
        {
            float val;
            xQueueReceive(ctx->xTempQueue, &val, 0);
            int len = snprintf(buf, sizeof(buf),"[QueueSet] Consumer: Temp = %.1f\r\n", (double)val);
            (void)len;
            DemoPrint(buf);
        }
        else if (xActiveMember == (QueueSetMemberHandle_t)ctx->xPressQueue)
        {
            float val;
            xQueueReceive(ctx->xPressQueue, &val, 0);
            int len = snprintf(buf, sizeof(buf),"[QueueSet] Consumer: Pressure = %.1f\r\n", (double)val);
            (void)len;
            DemoPrint(buf);
        }
        else if (xActiveMember == (QueueSetMemberHandle_t)ctx->xAlarmSem)
        {
            xSemaphoreTake(ctx->xAlarmSem, 0);
            DemoPrint("[QueueSet] Consumer: ALARM triggered!\r\n");
        }
        else
        {
            DemoPrint("[QueueSet] Consumer: timeout waiting\r\n");
            break;
        }
    }

    xTaskNotifyGive(ctx->parent);
    vTaskDelete(NULL);
}

static void Demo_QueueSets(void)
{
    DemoPrint("\r\n=== Demo 8: Queue Sets ===\r\n");

    static QueueSetDemoCtx_t ctx;

    ctx.xTempQueue  = xQueueCreate(QSET_QUEUE_LEN, sizeof(float));
    ctx.xPressQueue = xQueueCreate(QSET_QUEUE_LEN, sizeof(float));
    ctx.xAlarmSem   = xSemaphoreCreateBinary();
    ctx.xQueueSet   = xQueueCreateSet(
        QSET_QUEUE_LEN + QSET_QUEUE_LEN + 1);
    ctx.parent      = xTaskGetCurrentTaskHandle();

    configASSERT(ctx.xTempQueue  != NULL);
    configASSERT(ctx.xPressQueue != NULL);
    configASSERT(ctx.xAlarmSem   != NULL);
    configASSERT(ctx.xQueueSet   != NULL);

    xQueueAddToSet(ctx.xTempQueue,  ctx.xQueueSet);
    xQueueAddToSet(ctx.xPressQueue, ctx.xQueueSet);
    xQueueAddToSet(ctx.xAlarmSem,   ctx.xQueueSet);

    TaskHandle_t xCons, xTemp, xPress;
    BaseType_t res;

    res = xTaskCreate(QueueSetConsumer, "QSCons",
        ADVANCED_DEMO_TASK_STACK_SIZE, &ctx,
        TASK_PRIORITY_LOW, &xCons);
    configASSERT(res == pdPASS);

    res = xTaskCreate(TempProducer, "QSTemp",
        ADVANCED_DEMO_TASK_STACK_SIZE, &ctx,
        TASK_PRIORITY_LOW, &xTemp);
    configASSERT(res == pdPASS);

    res = xTaskCreate(PressProducer, "QSPress",
        ADVANCED_DEMO_TASK_STACK_SIZE, &ctx,
        TASK_PRIORITY_LOW, &xPress);
    configASSERT(res == pdPASS);

    /* Wait for consumer to finish */
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10000));
    vTaskDelay(pdMS_TO_TICKS(100));

    /* Clean up: remove from set, delete queues, semaphore, queue set */
    xQueueRemoveFromSet(ctx.xTempQueue,  ctx.xQueueSet);
    xQueueRemoveFromSet(ctx.xPressQueue, ctx.xQueueSet);
    xQueueRemoveFromSet(ctx.xAlarmSem,   ctx.xQueueSet);

    vQueueDelete(ctx.xTempQueue);
    vQueueDelete(ctx.xPressQueue);
    vSemaphoreDelete(ctx.xAlarmSem);
    vQueueDelete(ctx.xQueueSet);

    DemoPrint("[QueueSet] Demo complete — resources cleaned up\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 9: Task Delete
 * ═══════════════════════════════════════════════════════════════════════ */

static void SelfDeletingTask(void *pv)
{
    DemoPrint("[TaskDelete] Worker running...\r\n");
    vTaskDelay(pdMS_TO_TICKS(500));
    DemoPrint("[TaskDelete] Worker done — self-deleting\r\n");
    vTaskDelete(NULL);
}

static void InfiniteTask(void *pv)
{
    (void)pv;
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

static void Demo_TaskDelete(void)
{
    DemoPrint("\r\n=== Demo 9: Task Delete ===\r\n");

    UBaseType_t taskCountBefore = uxTaskGetNumberOfTasks();
    char buf[80];
    int len;

    /* Case 1: Self-deletion */
    DemoPrint("[TaskDelete] Case 1: Self-deleting task\r\n");
    TaskHandle_t xWorker;
    BaseType_t res = xTaskCreate(SelfDeletingTask, "Worker",
        ADVANCED_DEMO_TASK_STACK_SIZE, NULL,
        TASK_PRIORITY_LOW, &xWorker);
    configASSERT(res == pdPASS);

    vTaskDelay(pdMS_TO_TICKS(1000));  /* Wait for worker to finish */

    /* Case 2: External deletion */
    DemoPrint("[TaskDelete] Case 2: Externally deleted task\r\n");
    TaskHandle_t xVictim;
    res = xTaskCreate(InfiniteTask, "Victim",
        ADVANCED_DEMO_TASK_STACK_SIZE, NULL,
        TASK_PRIORITY_LOW, &xVictim);
    configASSERT(res == pdPASS);

    vTaskDelay(pdMS_TO_TICKS(200));
    vTaskDelete(xVictim);
    DemoPrint("[TaskDelete] Victim task deleted externally\r\n");

    /* Let idle task reclaim memory */
    vTaskDelay(pdMS_TO_TICKS(100));

    UBaseType_t taskCountAfter = uxTaskGetNumberOfTasks();
    len = snprintf(buf, sizeof(buf),
        "[TaskDelete] Tasks before=%lu, after=%lu %s\r\n",
        (unsigned long)taskCountBefore,
        (unsigned long)taskCountAfter,
        (taskCountAfter == taskCountBefore) ? "OK" : "MISMATCH");
    (void)len;
    DemoPrint(buf);

    DemoPrint("[TaskDelete] Demo complete\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 10: Task Suspend / Resume
 * ═══════════════════════════════════════════════════════════════════════ */

static volatile uint32_t blinkCount = 0;

static void BlinkTask(void *pv)
{
    (void)pv;
    for (;;)
    {
        blinkCount++;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void Demo_TaskSuspendResume(void)
{
    DemoPrint("\r\n=== Demo 10: Task Suspend / Resume ===\r\n");

    blinkCount = 0;
    char buf[100];
    int len;

    TaskHandle_t xBlinker;
    BaseType_t res = xTaskCreate(BlinkTask, "Blinker",
        ADVANCED_DEMO_TASK_STACK_SIZE, NULL,
        TASK_PRIORITY_MEDIUM, &xBlinker);
    configASSERT(res == pdPASS);

    /* Let it run for 500ms */
    vTaskDelay(pdMS_TO_TICKS(500));
    uint32_t countBeforeSuspend = blinkCount;
    len = snprintf(buf, sizeof(buf),
        "[Suspend] Counter before suspend: %lu\r\n",
        (unsigned long)countBeforeSuspend);
    (void)len;
    DemoPrint(buf);

    /* Suspend the task */
    vTaskSuspend(xBlinker);
    DemoPrint("[Suspend] Task suspended\r\n");

    /* Wait 500ms — counter should not change */
    vTaskDelay(pdMS_TO_TICKS(500));
    uint32_t countDuringSuspend = blinkCount;
    len = snprintf(buf, sizeof(buf),
        "[Suspend] Counter during suspend: %lu %s\r\n",
        (unsigned long)countDuringSuspend,
        (countDuringSuspend == countBeforeSuspend) ? "FROZEN OK" : "FAIL");
    (void)len;
    DemoPrint(buf);

    /* Resume the task */
    vTaskResume(xBlinker);
    DemoPrint("[Suspend] Task resumed\r\n");

    /* Wait 500ms — counter should increase */
    vTaskDelay(pdMS_TO_TICKS(500));
    uint32_t countAfterResume = blinkCount;
    len = snprintf(buf, sizeof(buf),
        "[Suspend] Counter after resume: %lu %s\r\n",
        (unsigned long)countAfterResume,
        (countAfterResume > countDuringSuspend) ? "RUNNING OK" : "FAIL");
    (void)len;
    DemoPrint(buf);

    vTaskDelete(xBlinker);
    DemoPrint("[Suspend] Demo complete — task deleted\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 11: Queue Send-to-Front
 * ═══════════════════════════════════════════════════════════════════════ */

typedef struct {
    uint8_t id;
    uint8_t isUrgent;
} PriorityMsg_t;

static void Demo_QueueSendToFront(void)
{
    DemoPrint("\r\n=== Demo 11: Queue Send-to-Front ===\r\n");

    QueueHandle_t xPrioQueue = xQueueCreate(10, sizeof(PriorityMsg_t));
    configASSERT(xPrioQueue != NULL);

    /* Enqueue 3 normal messages at back */
    PriorityMsg_t normal1 = { .id = 1, .isUrgent = 0 };
    PriorityMsg_t normal2 = { .id = 2, .isUrgent = 0 };
    PriorityMsg_t normal3 = { .id = 3, .isUrgent = 0 };
    xQueueSendToBack(xPrioQueue, &normal1, 0);
    xQueueSendToBack(xPrioQueue, &normal2, 0);
    xQueueSendToBack(xPrioQueue, &normal3, 0);

    /* Insert urgent message at FRONT */
    PriorityMsg_t urgent = { .id = 99, .isUrgent = 1 };
    xQueueSendToFront(xPrioQueue, &urgent, 0);

    DemoPrint("[SendToFront] Queue: [urgent(99), normal(1), normal(2), normal(3)]\r\n");

    /* Receive and verify order */
    PriorityMsg_t rx;
    char buf[80];
    int len;
    uint8_t expectedOrder[] = { 99, 1, 2, 3 };
    BaseType_t allOk = pdTRUE;

    for (int i = 0; i < 4; i++)
    {
        xQueueReceive(xPrioQueue, &rx, 0);
        len = snprintf(buf, sizeof(buf),
            "[SendToFront] Received: id=%u urgent=%u %s\r\n",
            rx.id, rx.isUrgent,
            (rx.id == expectedOrder[i]) ? "OK" : "WRONG ORDER");
        (void)len;
        DemoPrint(buf);
        if (rx.id != expectedOrder[i])
        {
            allOk = pdFALSE;
        }
    }

    len = snprintf(buf, sizeof(buf),
        "[SendToFront] Priority messaging: %s\r\n",
        (allOk == pdTRUE) ? "urgent msg 99 received first — OK" : "FAIL");
    (void)len;
    DemoPrint(buf);

    vQueueDelete(xPrioQueue);
    DemoPrint("[SendToFront] Demo complete\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 12: Queue Peek
 * ═══════════════════════════════════════════════════════════════════════ */

static void Demo_QueuePeek(void)
{
    DemoPrint("\r\n=== Demo 12: Queue Peek ===\r\n");

    QueueHandle_t xPeekQueue = xQueueCreate(5, sizeof(uint32_t));
    configASSERT(xPeekQueue != NULL);

    uint32_t sentValue = 0xDEADBEEF;
    xQueueSend(xPeekQueue, &sentValue, 0);
    DemoPrint("[QueuePeek] Sent 0xDEADBEEF to queue\r\n");

    char buf[80];
    int len;

    /* Peek 1 */
    uint32_t peeked1 = 0;
    xQueuePeek(xPeekQueue, &peeked1, 0);
    UBaseType_t waitingAfterPeek1 = uxQueueMessagesWaiting(xPeekQueue);
    len = snprintf(buf, sizeof(buf),
        "[QueuePeek] Peek 1: 0x%08lX (queue length %lu) %s\r\n",
        (unsigned long)peeked1,
        (unsigned long)waitingAfterPeek1,
        (peeked1 == 0xDEADBEEF && waitingAfterPeek1 == 1) ? "OK" : "FAIL");
    (void)len;
    DemoPrint(buf);

    /* Peek 2 */
    uint32_t peeked2 = 0;
    xQueuePeek(xPeekQueue, &peeked2, 0);
    UBaseType_t waitingAfterPeek2 = uxQueueMessagesWaiting(xPeekQueue);
    len = snprintf(buf, sizeof(buf),
        "[QueuePeek] Peek 2: 0x%08lX (queue length %lu) %s\r\n",
        (unsigned long)peeked2,
        (unsigned long)waitingAfterPeek2,
        (peeked2 == 0xDEADBEEF && waitingAfterPeek2 == 1) ? "OK" : "FAIL");
    (void)len;
    DemoPrint(buf);

    /* Destructive receive */
    uint32_t received = 0;
    xQueueReceive(xPeekQueue, &received, 0);
    UBaseType_t waitingAfterRecv = uxQueueMessagesWaiting(xPeekQueue);
    len = snprintf(buf, sizeof(buf),
        "[QueuePeek] Receive: 0x%08lX (queue now %s) %s\r\n",
        (unsigned long)received,
        (waitingAfterRecv == 0) ? "empty" : "NOT empty",
        (received == 0xDEADBEEF && waitingAfterRecv == 0) ? "OK" : "FAIL");
    (void)len;
    DemoPrint(buf);

    DemoPrint("[QueuePeek] Non-destructive read verified\r\n");
    vQueueDelete(xPeekQueue);
    DemoPrint("[QueuePeek] Demo complete\r\n");
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 13: Stack High Water Mark
 * ═══════════════════════════════════════════════════════════════════════ */

static void Demo_StackHighWaterMark(void)
{
    TaskHandle_t tasks[] = {
        SensorTask_GetHandle(),
        ProcessingTask_GetHandle(),
        LoggerTask_GetHandle(),
        CLITask_GetHandle(),
        StatsTask_GetHandle(),
        LEDTask_GetHandle()
    };
    const char *names[] = {
        "Sensor", "Processing", "Logger", "CLI", "Stats", "LED"
    };

    if (xSemaphoreTake(SharedResources_GetUartMutex(),
                       pdMS_TO_TICKS(500)) == pdPASS)
    {
        char buf[128];
        int len;

        len = snprintf(buf, sizeof(buf),
            "\r\n=== Stack High Water Marks ===\r\n");
        HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)buf, (uint16_t)len,
                          HAL_MAX_DELAY);

        for (int i = 0; i < 6; i++)
        {
            if (tasks[i] != NULL)
            {
                UBaseType_t hwm = uxTaskGetStackHighWaterMark(tasks[i]);
                len = snprintf(buf, sizeof(buf),
                    "  %-12s: %lu words free (min ever)\r\n",
                    names[i], (unsigned long)hwm);
                HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)buf,
                                  (uint16_t)len, HAL_MAX_DELAY);
            }
        }

        len = snprintf(buf, sizeof(buf),
            "==============================\r\n");
        HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)buf, (uint16_t)len,
                          HAL_MAX_DELAY);

        xSemaphoreGive(SharedResources_GetUartMutex());
    }
}

/* ═══════════════════════════════════════════════════════════════════════
 *  Demo 14: Deferred Interrupt Processing
 * ═══════════════════════════════════════════════════════════════════════ */

static void DeferredWorkFunction(void *pvParam1, uint32_t ulParam2)
{
    uint32_t isrTimestamp = (uint32_t)(uintptr_t)pvParam1;
    uint32_t eventCode = ulParam2;

    if (xSemaphoreTake(SharedResources_GetUartMutex(),
                       pdMS_TO_TICKS(500)) == pdPASS)
    {
        char buf[128];
        int len = snprintf(buf, sizeof(buf),
            "[Deferred] ISR event %lu at tick %lu, processed at tick %lu\r\n",
            (unsigned long)eventCode,
            (unsigned long)isrTimestamp,
            (unsigned long)xTaskGetTickCount());
        HAL_UART_Transmit(SharedResources_get_uart(), (uint8_t *)buf, (uint16_t)len,
                          HAL_MAX_DELAY);
        xSemaphoreGive(SharedResources_GetUartMutex());
    }
}

static void Demo_DeferredISR(void)
{
    DemoPrint("\r\n=== Demo 14: Deferred Interrupt Processing ===\r\n");

    /* Use the non-ISR variant for demo purposes */
    BaseType_t result = xTimerPendFunctionCall(
        DeferredWorkFunction,
        (void *)(uintptr_t)xTaskGetTickCount(),
        42,  /* event code */
        pdMS_TO_TICKS(100));

    if (result == pdPASS)
    {
        DemoPrint("[Deferred] Deferred ISR work scheduled successfully\r\n");
        vTaskDelay(pdMS_TO_TICKS(200));  /* Let daemon process it */
    }
    else
    {
        DemoPrint("[Deferred] Error: timer command queue full\r\n");
    }

    DemoPrint("[Deferred] Demo complete\r\n");
}
