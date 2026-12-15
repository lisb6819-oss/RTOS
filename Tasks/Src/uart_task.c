#include "uart_task.h"
#include "task_internal.h"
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

UART_Result UART_RTOS_Send(const void *data, size_t length)
{
    if (data == NULL || length == 0U) {
        return UART_INVALID;
    }
    if (length > UART_MAX_BYTES) {
        return UART_TOO_LONG;
    }
    if (messages == NULL) {
        return UART_NOT_READY;
    }

    Message message = {.length = (uint16_t)length};
    memcpy(message.data, data, length);
    return xQueueSend(messages, &message, 0) == pdPASS ? UART_QUEUED : UART_QUEUE_FULL;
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
