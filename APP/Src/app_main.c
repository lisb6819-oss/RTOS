#include "app_main.h"
#include "app_key.h"
#include "app_display.h"
#include "led_task.h"
#include "app_uart.h"

void App_Init(void)
{
    App_Key_Init();
    App_Display_Init();
    APP_UART_Init();

    LEDTask_SetBlink(500, 200U);
}
