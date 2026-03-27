/**
 * @file    led_task.h
 * @brief   Public API for the LED visual feedback task.
 *
 * Receives task notifications with encoded LED pattern values and
 * drives GPIO pins to produce visual feedback (slow blink, fast blink,
 * solid on, SOS pattern).
 */

#ifndef LED_TASK_H
#define LED_TASK_H

#include "FreeRTOS.h"
#include "task.h"

/**
 * @brief  Create the LED task.
 *
 * Calls xTaskCreate with the configured stack size and priority.
 * Halts via configASSERT if creation fails.
 * Must be called before vTaskStartScheduler().
 */
void LEDTask_Init(void);

/**
 * @brief  LED task entry point (infinite loop).
 *
 * Blocks on xTaskNotifyWait waiting for pattern commands,
 * decodes the notification value to an LEDPattern_t, and
 * drives GPIO accordingly.
 *
 * @param pvParameters  Unused (NULL).
 */
void LEDTask_Entry(void *pvParameters);

/**
 * @brief  Get the LED task handle.
 * @return TaskHandle_t  Handle to the LED task.
 */
TaskHandle_t LEDTask_GetHandle(void);

#endif /* LED_TASK_H */
