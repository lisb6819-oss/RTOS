#include "app_display.h"
#include "display_task.h"

void App_Display_Init(void)
{
    DisplayTask_SetBackground(0xFFFFU); /* 白色 */
}
