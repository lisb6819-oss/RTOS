#include "key_task.h"
#include "task_internal.h"
#include "bsp_key.h"
#include "multi_button.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

_Static_assert((configTICK_RATE_HZ * TICKS_INTERVAL) % 1000U == 0U,
               "Button scan requires whole ticks");

static Button buttons[2];
static QueueHandle_t events;
static void (*dispatch)(KeyEvent);
static volatile uint32_t scan_drops;
static volatile uint32_t exti_drops;

void KeyTask_Register(void (*handler)(KeyEvent))
{
    dispatch = handler;
}

/* MultiButton 在扫描任务内同步回调，队列满时不能等待。 */
static void OnButton(Button *button, void *context)
{
    (void)context;
    KeyEvent event;
    switch (button_get_event(button)) {
    case BTN_SINGLE_CLICK:
        event = button->button_id == 0 ? KEY0_SINGLE : KEY1_SINGLE;
        break;
    case BTN_DOUBLE_CLICK:
        event = button->button_id == 0 ? KEY0_DOUBLE : KEY1_DOUBLE;
        break;
    case BTN_LONG_PRESS_START:
        event = button->button_id == 0 ? KEY0_LONG : KEY1_LONG;
        break;
    default:
        return;
    }
    if (xQueueSend(events, &event, 0) != pdPASS) {
        ++scan_drops;
    }
}

static void OnUpISR(void)
{
    BaseType_t woken = pdFALSE;
    KeyEvent event = KEY_UP_PRESSED;
    if (xQueueSendFromISR(events, &event, &woken) != pdPASS) {
        ++exti_drops;
    }
    portYIELD_FROM_ISR(woken);
}

static void Scan(void *argument)
{
    (void)argument;
    /* 此时队列已创建且调度器已运行，启动期间的 EXTI 无需访问内核。 */
    BSP_Key_RegisterUpISR(OnUpISR);
    const TickType_t interval = pdMS_TO_TICKS(TICKS_INTERVAL);
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&wake, interval);
        button_ticks();
        /* 错过整周期时跳过历史采样，避免连续读取干扰消抖。 */
        TickType_t now = xTaskGetTickCount();
        if ((TickType_t)(now - wake) >= interval) {
            wake = now;
        }
    }
}

static void Dispatch(void *argument)
{
    (void)argument;
    KeyEvent event;
    for (;;) {
        if (xQueueReceive(events, &event, portMAX_DELAY) == pdPASS) {
            dispatch(event);
        }
    }
}

bool KeyTask_Create(void)
{
    events = xQueueCreate(8, sizeof(KeyEvent));
    if (events == NULL || dispatch == NULL) {
        return false;
    }
    for (uint8_t i = 0; i < 2U; ++i) {
        Button *button = &buttons[i];
        button_init(button, BSP_Key_Read, BSP_KEY_ACTIVE_LEVEL, i);
        button_attach(button, BTN_SINGLE_CLICK, OnButton, NULL);
        button_attach(button, BTN_DOUBLE_CLICK, OnButton, NULL);
        button_attach(button, BTN_LONG_PRESS_START, OnButton, NULL);
        if (button_start(button) != 0) {
            return false;
        }
    }
    return xTaskCreate(Dispatch, "KeyEvent", 256, NULL, 1, NULL) == pdPASS &&
           xTaskCreate(Scan, "Button", 192, NULL, 3, NULL) == pdPASS;
}
