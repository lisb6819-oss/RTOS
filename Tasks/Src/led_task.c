#include "led_task.h"
#include "task_internal.h"
#include "bsp_led.h"
#include "FreeRTOS.h"
#include "task.h"

typedef struct {
    uint8_t id;
    TickType_t interval;
} Blink;

static Blink settings[2];

void LEDTask_SetBlink(uint32_t led0_ms, uint32_t led1_ms)
{
    settings[0] = (Blink){0, pdMS_TO_TICKS(led0_ms)};
    settings[1] = (Blink){1, pdMS_TO_TICKS(led1_ms)};
}

static void BlinkTask(void *argument)
{
    const Blink *blink = argument;
    for (;;) {
        BSP_LED_Toggle(blink->id);
        vTaskDelay(blink->interval);
    }
}

bool LEDTask_Create(void)
{
    return settings[0].interval && settings[1].interval &&
        xTaskCreate(BlinkTask, "LED0", 128, &settings[0], 1, NULL) == pdPASS &&
        xTaskCreate(BlinkTask, "LED1", 128, &settings[1], 1, NULL) == pdPASS;
}
