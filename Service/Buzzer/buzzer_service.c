#include "buzzer_service.h"
#include "bsp_buzzer.h"
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

static TimerHandle_t buzzer_timer;

static void BuzzerTimerCallback(TimerHandle_t xTimer);

bool BuzzerService_Init(void)
{
    BSP_Buzzer_Off();

    buzzer_timer = xTimerCreate("BuzzerTimer", pdMS_TO_TICKS(100U), pdFALSE, NULL, BuzzerTimerCallback);
    return buzzer_timer != NULL;
}

void BuzzerService_Request(void)
{
    if (buzzer_timer == NULL)
        return;

    // 立即开启蜂鸣器
    BSP_Buzzer_On();

    // 启动或复位软件定时器
    if (xTimerReset(buzzer_timer, 0) != pdPASS)
    {
        // 命令发送失败，避免蜂鸣器一直响
        BSP_Buzzer_Off();
    }
}


static void BuzzerTimerCallback(TimerHandle_t xTimer)
{
    (void)xTimer;

    // 100ms到期后关闭蜂鸣器
    BSP_Buzzer_Off();
}