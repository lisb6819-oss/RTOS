#include "uart_task.h"
#include "task_create.h"
#include "bsp_uart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>

typedef struct {
    uint16_t length;
    uint8_t data[UART_MAX_BYTES];
} Message;

static QueueHandle_t messages;
static volatile uint32_t tx_errors;
static volatile uint32_t tx_completed;

UART_Result UART_RTOS_Send(const char *message)
{
    if (message == NULL || message[0] == '\0') {
        return UART_INVALID;
    }
    const size_t length = strlen(message);
    if (length > UART_MAX_BYTES) {
        return UART_TOO_LONG;
    }
    if (messages == NULL) {
        return UART_NOT_READY;
    }

    Message item = {.length = (uint16_t)length};
    memcpy(item.data, message, length);
    return xQueueSend(messages, &item, 0) == pdPASS ? UART_QUEUED : UART_QUEUE_FULL;
}

static void Gatekeeper(void *argument)
{
    (void)argument;
    Message message;
    for (;;) {
        if (xQueueReceive(messages, &message, portMAX_DELAY) == pdPASS) {
            if (BSP_UART_Transmit(message.data, message.length)) {
                ++tx_completed;
            } else {
                /* 超时可能已发出部分字节，避免重发造成重复。 */
                ++tx_errors;
            }
        }
    }
}

bool UARTTask_Create(void)
{
    messages = xQueueCreate(8, sizeof(Message));
    return messages != NULL &&
        xTaskCreate(Gatekeeper, "UART1Gatekeeper", 256, NULL, 2, NULL) == pdPASS;
}
