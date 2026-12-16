#include "app_key.h"
#include "key_task.h"
#include "led_task.h"
#include "buzzer_task.h"
#include "uart_task.h"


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

        LEDTask_Toggle(0);

        break;
    }
    case KEY0_DOUBLE:
        key0_event = 2U;
        message = "KEY0 double\r\n";
        break;
    case KEY0_LONG:
        key0_event = 3U;
        message = "KEY0 long\r\n";

        LEDTask_Set(0, true);

        break;
    case KEY1_SINGLE: {
        key1_event = 4U;
        message = "KEY1 single\r\n";

        LEDTask_Toggle(1);
        break;
    }
    case KEY1_DOUBLE:
        key1_event = 5U;
        message = "KEY1 double\r\n";
        break;
    case KEY1_LONG:
        key1_event = 6U;
        message = "KEY1 long\r\n";

        LEDTask_Set(1, true);

        break;
    case KEY_UP_PRESSED:
        message = "KEY_UP pressed\r\n";
        break;
    default:
        return;
    }

    Buzzer_Request();
    if (UART_RTOS_Send(message) != UART_QUEUED) {
        ++rejected_messages;
    }
}

void App_Key_Init(void)
{
    KeyTask_Register(HandleKey);
}
