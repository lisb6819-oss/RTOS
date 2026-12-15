#include "app_main.h"
#include "app_key.h"
#include "app_display.h"
#include "led_task.h"

void App_Init(void)
{
    App_Key_Init();
    App_Display_Init();
    LEDTask_SetBlink(1000U, 200U);
}
