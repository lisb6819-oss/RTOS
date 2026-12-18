#include "input_task.h"
#include "led_service.h"
#include "buzzer_service.h"
#include "uart_service.h"
#include "bsp_key.h"
#include "multi_button.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

_Static_assert((configTICK_RATE_HZ * TICKS_INTERVAL) % 1000U == 0U,
               "Button scan requires whole ticks");

typedef enum {
    KEY0_SINGLE, KEY0_DOUBLE, KEY0_LONG,
    KEY1_SINGLE, KEY1_DOUBLE, KEY1_LONG,
    KEY_UP_PRESSED
} KeyEvent;

static void HandleKey(KeyEvent event);

static Button buttons[2];
static QueueHandle_t events;
static volatile uint32_t scan_drops;
static volatile uint32_t exti_drops;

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
            HandleKey(event);
        }
    }
}

bool InputTask_Create(void)
{
    events = xQueueCreate(8, sizeof(KeyEvent));
    if (events == NULL) {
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

/* 保留原调试观察值，KEY0 为 1~3，KEY1 为 4~6。 */
static volatile uint32_t key0_event;
static volatile uint32_t key1_event;
static volatile uint32_t rejected_messages;

static void HandleKey(KeyEvent event)
{
    const char *message;
    switch (event) {
    case KEY0_SINGLE: {
        key0_event = 1U;
        message = "KEY0 single\r\n";

        LEDService_Toggle(0);

        break;
    }
    case KEY0_DOUBLE:
        key0_event = 2U;
        message = "KEY0 double\r\n";
        break;
    case KEY0_LONG:
        key0_event = 3U;
        message = "KEY0 long\r\n";

        LEDService_Set(0, true);

        break;
    case KEY1_SINGLE: {
        key1_event = 4U;
        message = "KEY1 single\r\n";

        LEDService_Toggle(1);
        
        break;
    }
    case KEY1_DOUBLE:
        key1_event = 5U;
        message = "KEY1 double\r\n";
        break;
    case KEY1_LONG:
        key1_event = 6U;
        message = "KEY1 long\r\n";

        LEDService_Set(1, true);

        break;
    case KEY_UP_PRESSED:
        message = "KEY_UP pressed\r\n";
        break;
    default:
        return;
    }

    BuzzerService_Request();
    if (UARTService_Send(message) != UART_QUEUED) {
        ++rejected_messages;
    }
}
