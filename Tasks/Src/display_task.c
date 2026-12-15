#include "display_task.h"
#include "task_internal.h"
#include "st7789.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

static uint16_t background;
static StaticSemaphore_t storage;
static SemaphoreHandle_t done;

void DisplayTask_SetBackground(uint16_t color)
{
    background = color;
}


static void TransferEndISR(void)
{
    BaseType_t woken = pdFALSE;
    (void)xSemaphoreGiveFromISR(done, &woken);
    portYIELD_FROM_ISR(woken);
}

static bool WaitTransfer(uint32_t timeout_ms)
{
    return xSemaphoreTake(done, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

static void DisplayTask(void *argument)
{
    (void)argument;
    ST7789_SetTransferHooks(TransferEndISR, WaitTransfer);
    ST7789_Init();
    ST7789_Fill_Color(background);
    /* 只有开机画面。以后需要刷新时在这里接收显示请求。 */
    vTaskDelete(NULL);
}


bool DisplayTask_Create(void)
{
    done = xSemaphoreCreateBinaryStatic(&storage);
    return done != NULL &&
        xTaskCreate(DisplayTask, "Display", 384, NULL, 1, NULL) == pdPASS;
}
