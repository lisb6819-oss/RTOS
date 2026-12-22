#include "usmart_task.h"
#include "usmart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

static QueueHandle_t lines;

bool USMARTTask_Submit(const USMARTLine *line)
{
    return lines != NULL && line != NULL && line->text[0] != '\0' &&
        xQueueSend(lines, line, 0) == pdPASS;
}

char *usmart_get_input_string(void)
{
    /* 仅 USMART 任务调用，返回的内容一直有效到下一次 scan。 */
    static USMARTLine current;
    if (xQueueReceive(lines, &current, portMAX_DELAY) != pdPASS) {
        return NULL;
    }
    current.text[PARM_LEN] = '\0';
    return current.text;
}

static void USMARTTask(void *argument)
{
    (void)argument;

    usmart_dev.init(0);

    for (;;) {
        usmart_dev.scan();
    }
}

bool USMARTTask_Create(void)
{
    lines = xQueueCreate(4, sizeof(USMARTLine));
    if (lines == NULL) {
        return false;
    }
    if (xTaskCreate(USMARTTask, "USMART", 768, NULL, 1, NULL) != pdPASS) {
        vQueueDelete(lines);
        lines = NULL;
        return false;
    }
    return true;
}
