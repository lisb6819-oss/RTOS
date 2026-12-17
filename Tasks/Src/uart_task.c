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
#define UART_RX_QUEUE_LEN 128

static QueueHandle_t RxQueue;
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

static void UARTTask_RxCallback(uint8_t data)
{
    BaseType_t task_woken = pdFALSE;

    xQueueSendFromISR( RxQueue, &data, &task_woken );

    portYIELD_FROM_ISR(task_woken);
}


UART_ProcessCallback_t uart_process_callback = NULL;
void TASK_UART_RegisterCallback(UART_ProcessCallback_t cb)
{
    uart_process_callback = cb;
}

static void UARTReceiveTask(void *argument)
{
    uint8_t data;
    uint8_t command[30];
    uint8_t command_index = 0;
    uint8_t command_length = 0;

    BSP_UART_RegisterCallback(UARTTask_RxCallback);

    BSP_UART_Receive_Start();

    for (;;) {

        if (xQueueReceive(RxQueue, &data, portMAX_DELAY) == pdPASS) {

            /* 在任务上下文中处理接收到的数据 */
            if(command_index == 0)
            {
                if(data ==0XAA) 
                {
                    command[command_index++] = data;
                }
            }else if(command_index == 1)
            {
                if(data <4 || data > sizeof(command)-1)
                {
                    command_index = 0;
                    continue;
                }else
                {
                    command_length = data;
                    command[command_index++] = data;
                }
            }else
            {
                command[command_index++] = data;
                if(command_index == command_length)
                {
                    uint8_t checksum = 0;
                    for(uint8_t i = 0; i < command_length - 1; i++)
                    {
                        checksum += command[i];
                    }
                    if(checksum == command[command_length - 1] && uart_process_callback != NULL)
                    {
                        uart_process_callback(command, command_length);
                    }
                    command_index = 0;
                }
            }

        }
    }
}

bool UARTTask_Create(void)
{
    messages = xQueueCreate(8, sizeof(Message));
    RxQueue = xQueueCreate(UART_RX_QUEUE_LEN, sizeof(uint8_t));
    return messages != NULL &&
        RxQueue != NULL &&
        xTaskCreate(UARTReceiveTask, "UART1Receive", 256, NULL, 2, NULL) == pdPASS &&
        xTaskCreate(Gatekeeper, "UART1Gatekeeper", 256, NULL, 2, NULL) == pdPASS;
}
