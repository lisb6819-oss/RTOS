#include "led_task.h"
#include "task_create.h"
#include "bsp_led.h"
#include "FreeRTOS.h"
#include "task.h"

typedef struct {
    uint8_t id;
    TickType_t interval;
} Blink;

typedef enum {
    LED_CMD_OFF = 0,
    LED_CMD_ON,
    LED_CMD_TOGGLE
} LEDCommand;

typedef struct {
    uint8_t led_id;
    LEDCommand cmd;
} LEDMessage;

QueueHandle_t LEDQueue;

static Blink settings[2];

void LEDTask_SetBlink(uint32_t led0_ms, uint32_t led1_ms)
{
    settings[0] = (Blink){0, pdMS_TO_TICKS(led0_ms)};
    settings[1] = (Blink){1, pdMS_TO_TICKS(led1_ms)};
}

static bool LEDTask_Send(uint8_t id, LEDCommand cmd)
{
    if (id >= BSP_LED_COUNT || LEDQueue == NULL) {
        return false;
    }

    LEDMessage message = {
        .led_id = id,
        .cmd = cmd
    };

    return xQueueSend(LEDQueue, &message, 0) == pdPASS;
}

bool LEDTask_Toggle(uint8_t id)
{
    return LEDTask_Send(id, LED_CMD_TOGGLE);
}

bool LEDTask_On(uint8_t id)
{
    return LEDTask_Send(id, LED_CMD_ON);
}

bool LEDTask_Off(uint8_t id)
{
    return LEDTask_Send(id, LED_CMD_OFF);
}
bool LEDTask_Set(uint8_t id, bool state)
{
    return LEDTask_Send(id, state ? LED_CMD_ON : LED_CMD_OFF);
}

static uint8_t led_states[BSP_LED_COUNT] = {0};

static void LEDTask(void *argument)
{
    LEDMessage message;

    for (;;) {
        if (xQueueReceive(LEDQueue,
                          &message,
                          portMAX_DELAY) == pdPASS) {

            uint8_t id = message.led_id;

            switch (message.cmd) {

            case LED_CMD_ON:
                led_states[id] = 1;
                break;

            case LED_CMD_OFF:
                led_states[id] = 0;
                break;

            case LED_CMD_TOGGLE:
                led_states[id] = !led_states[id];
                break;

            default:
                continue;
            }

            BSP_LED_Write(id, led_states[id]);
        }
    }
}

bool LEDTask_Create(void)
{
    LEDQueue = xQueueCreate(8, sizeof(LEDMessage));
    return LEDQueue != NULL &&
        xTaskCreate(LEDTask, "LED", 128, NULL, 1, NULL) == pdPASS;
}
