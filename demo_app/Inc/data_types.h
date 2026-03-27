/**
 * @file    data_types.h
 * @brief   Shared data types for the FreeRTOS STM32WBA demo application.
 *
 * Defines every struct and enum that crosses module boundaries so that
 * all compilation units share identical type layouts.
 */

#ifndef DATA_TYPES_H
#define DATA_TYPES_H

#include <stdint.h>

/* ── Sensor data passed through the message queue ──────────────────── */
typedef struct {
    uint32_t timestamp;      /**< Tick count at time of reading           */
    uint16_t adcRawValue;    /**< Raw 12-bit ADC reading (0–4095)         */
    float    voltage;        /**< Converted voltage (0.0 – 3.3 V)        */
    uint8_t  channelId;      /**< ADC channel identifier                  */
    uint8_t  sequenceNum;    /**< Rolling sequence number (0–255)         */
} SensorData_t;

/* ── Runtime statistics snapshot ───────────────────────────────────── */
typedef struct {
    uint32_t uptimeTicks;          /**< System uptime in ticks              */
    uint32_t freeHeapBytes;        /**< Current free heap                   */
    uint32_t minEverFreeHeapBytes; /**< Minimum free heap since boot        */
    uint32_t totalTaskCount;       /**< Number of active tasks              */
    uint32_t sensorSampleCount;    /**< Total sensor readings taken         */
    uint32_t processedCount;       /**< Total readings processed            */
    uint32_t queueHighWaterMark;   /**< Max queue occupancy seen            */
} SystemStats_t;

/* ── CLI command types ─────────────────────────────────────────────── */
typedef enum {
    CLI_CMD_STATUS,    /**< Print system status                          */
    CLI_CMD_STATS,     /**< Trigger stats report                         */
    CLI_CMD_PRIORITY,  /**< Change task priority                         */
    CLI_CMD_DEMO,      /**< Run a specific demo scenario                 */
    CLI_CMD_HELP,      /**< Print help text                              */
    CLI_CMD_UNKNOWN    /**< Unrecognised command                         */
} CLICommandType_t;

/* ── Parsed CLI command ────────────────────────────────────────────── */
typedef struct {
    CLICommandType_t type;   /**< Command type                            */
    uint8_t          arg1;   /**< Generic argument (e.g. task ID)         */
    uint8_t          arg2;   /**< Generic argument (e.g. new priority)    */
} CLICommand_t;

/* ── LED pattern identifiers ──────────────────────────────────────── */
typedef enum {
    LED_PATTERN_IDLE   = 0x00,  /**< Slow blink  – system idle           */
    LED_PATTERN_ACTIVE = 0x01,  /**< Fast blink  – processing active     */
    LED_PATTERN_ALERT  = 0x02,  /**< Solid on    – threshold exceeded    */
    LED_PATTERN_ERROR  = 0x03   /**< SOS pattern – error condition       */
} LEDPattern_t;

#endif /* DATA_TYPES_H */
