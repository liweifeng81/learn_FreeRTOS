/**
 * @file    app_config.h
 * @brief   FreeRTOS application configuration constants for STM32WBA demo.
 *
 * Centralises every tuneable constant so that task modules, shared-resources
 * initialisation, and property-based tests can all reference a single
 * source of truth.
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"          /* pdMS_TO_TICKS, configMAX_PRIORITIES */
#include "data_types.h"        /* SensorData_t – needed for queue item size */

/* ── Task priorities (higher number = higher priority) ─────────────── */
#define TASK_PRIORITY_LOW       (1)
#define TASK_PRIORITY_MEDIUM    (2)
#define TASK_PRIORITY_HIGH      (3)

/* ── Task stack sizes (in words, not bytes) ────────────────────────── */
#define SENSOR_TASK_STACK_SIZE      (256)
#define PROCESSING_TASK_STACK_SIZE  (512)
#define LOGGER_TASK_STACK_SIZE      (256)
#define CLI_TASK_STACK_SIZE         (512)
#define STATS_TASK_STACK_SIZE       (512)
#define LED_TASK_STACK_SIZE         (128)

/* ── Queue configuration ───────────────────────────────────────────── */
#define SENSOR_QUEUE_LENGTH         (10)
#define SENSOR_QUEUE_ITEM_SIZE      (sizeof(SensorData_t *))

/* ── Timer configuration ───────────────────────────────────────────── */
#define STATS_TIMER_PERIOD_MS       (30000)

/* ── Sensor configuration ──────────────────────────────────────────── */
#define SENSOR_SAMPLE_PERIOD_MS     (5000)
#define SENSOR_ALERT_THRESHOLD_V    (2.5f)

/* ── Counting semaphore for resource pool ──────────────────────────── */
#define RESOURCE_POOL_MAX_COUNT     (3)

/* ── Advanced demo configuration ───────────────────────────────────── */
#define ADVANCED_DEMO_TASK_STACK_SIZE  (256)
#define STREAM_BUF_SIZE               (128)
#define STREAM_TRIGGER_LVL            (10)
#define MSG_BUF_SIZE                  (256)

#endif /* APP_CONFIG_H */
