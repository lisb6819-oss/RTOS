#include "buzzer_task.h"
#include "task_internal.h"
#include "bsp_buzzer.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

static SemaphoreHandle_t request;

void Buzzer_Request(void)
{
    /* 二值信号量已满时保留原来的一个待处理请求。 */
    (void)xSemaphoreGive(request);
}

static void BuzzerTask(void *argument)
{
    (void)argument;
    for (;;) {
        if (xSemaphoreTake(request, portMAX_DELAY) == pdTRUE) {
            BSP_Buzzer_On();
            vTaskDelay(pdMS_TO_TICKS(100U));
            BSP_Buzzer_Off();
        }
    }
}

bool BuzzerTask_Create(void)
{
    request = xSemaphoreCreateBinary();
    return request != NULL &&
        xTaskCreate(BuzzerTask, "Buzzer", 128, NULL, 1, NULL) == pdPASS;
}
