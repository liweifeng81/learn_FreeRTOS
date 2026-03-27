/**
 * @file    led_task.c
 * @brief   LED visual feedback task implementation.
 *
 * Blocks on xTaskNotifyWait for LED pattern commands from the
 * processing task.  Decodes the notification value to an LEDPattern_t
 * and drives GPIO pins to produce the corresponding visual pattern:
 *   - IDLE:   slow blink  (~500 ms toggle)
 *   - ACTIVE: fast blink  (~100 ms toggle)
 *   - ALERT:  solid on
 *   - ERROR:  SOS pattern (3 short, 3 long, 3 short)
 */

#include "led_task.h"
#include "app_config.h"
#include "data_types.h"
#include "main.h"

/* ── LED GPIO configuration (set by STM32CubeMX) ──────────────────── */
#ifndef LED_GPIO_PORT
#define LED_GPIO_PORT   GPIOB
#endif

#ifndef LED_GPIO_PIN
#define LED_GPIO_PIN    GPIO_PIN_4
#endif

/* ── Timing constants (milliseconds) ──────────────────────────────── */
#define LED_SLOW_BLINK_MS   (500)
#define LED_FAST_BLINK_MS   (100)
#define LED_SOS_SHORT_MS    (150)
#define LED_SOS_LONG_MS     (400)
#define LED_SOS_GAP_MS      (150)
#define LED_SOS_WORD_GAP_MS (700)

/* ── Static state ──────────────────────────────────────────────────── */
static TaskHandle_t ledTaskHandle = NULL;

/* ── Private helpers ───────────────────────────────────────────────── */

/**
 * @brief  Drive the SOS blink pattern (3 short, 3 long, 3 short).
 */
static void LED_PlaySOSPattern(void)
{
    uint8_t i;

    /* 3 short blinks */
    for (i = 0; i < 3; i++)
    {
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_SET);
        vTaskDelay(pdMS_TO_TICKS(LED_SOS_SHORT_MS));
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_RESET);
        vTaskDelay(pdMS_TO_TICKS(LED_SOS_GAP_MS));
    }

    /* 3 long blinks */
    for (i = 0; i < 3; i++)
    {
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_SET);
        vTaskDelay(pdMS_TO_TICKS(LED_SOS_LONG_MS));
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_RESET);
        vTaskDelay(pdMS_TO_TICKS(LED_SOS_GAP_MS));
    }

    /* 3 short blinks */
    for (i = 0; i < 3; i++)
    {
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_SET);
        vTaskDelay(pdMS_TO_TICKS(LED_SOS_SHORT_MS));
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_RESET);
        vTaskDelay(pdMS_TO_TICKS(LED_SOS_GAP_MS));
    }

    /* Word gap before pattern can repeat */
    vTaskDelay(pdMS_TO_TICKS(LED_SOS_WORD_GAP_MS));
}

/* ── Public API ────────────────────────────────────────────────────── */

void LEDTask_Init(void)
{
    BaseType_t result = xTaskCreate(
        LEDTask_Entry,
        "LED",
        LED_TASK_STACK_SIZE,
        NULL,
        TASK_PRIORITY_LOW,
        &ledTaskHandle);
    configASSERT(result == pdPASS);
}

void LEDTask_Entry(void *pvParameters)
{
    (void)pvParameters;

    uint32_t notificationValue = 0;

    for (;;)
    {
        /* Block until notified with a pattern value */
        if (xTaskNotifyWait(0, 0xFFFFFFFF, &notificationValue,
                            portMAX_DELAY) == pdPASS)
        {
            LEDPattern_t pattern = (LEDPattern_t)notificationValue;

            switch (pattern)
            {
                case LED_PATTERN_IDLE:
                    /* Slow blink: toggle every ~500 ms */
                    HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_GPIO_PIN);
                    vTaskDelay(pdMS_TO_TICKS(LED_SLOW_BLINK_MS));
                    break;

                case LED_PATTERN_ACTIVE:
                    /* Fast blink: toggle every ~100 ms */
                    HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_GPIO_PIN);
                    vTaskDelay(pdMS_TO_TICKS(LED_FAST_BLINK_MS));
                    break;

                case LED_PATTERN_ALERT:
                    /* Solid on */
                    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN,
                                     GPIO_PIN_SET);
                    break;

                case LED_PATTERN_ERROR:
                    /* SOS pattern */
                    LED_PlaySOSPattern();
                    break;

                default:
                    /* Unknown pattern — turn LED off */
                    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN,
                                     GPIO_PIN_RESET);
                    break;
            }
        }
    }
}

TaskHandle_t LEDTask_GetHandle(void)
{
    return ledTaskHandle;
}
