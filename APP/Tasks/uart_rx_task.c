#include "uart_rx_task.h"
#include "led_service.h"
#include "bsp_uart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define UART_RX_QUEUE_LEN 128

static QueueHandle_t RxQueue;

static void HandleCommand(const uint8_t *command, uint8_t command_length);

static void UARTRxTask_Callback(uint8_t data)
{
    BaseType_t task_woken = pdFALSE;

    xQueueSendFromISR(RxQueue, &data, &task_woken);

    portYIELD_FROM_ISR(task_woken);
}

static void UARTReceiveTask(void *argument)
{
    (void)argument;
    uint8_t data;
    uint8_t command[30];
    uint8_t command_index = 0;
    uint8_t command_length = 0;

    BSP_UART_RegisterCallback(UARTRxTask_Callback);

    BSP_UART_Receive_Start();

    for (;;) {

        if (xQueueReceive(RxQueue, &data, portMAX_DELAY) == pdPASS) {

            /* 在任务上下文中处理接收到的数据 */
            if (command_index == 0) {
                if (data == 0XAA) {
                    command[command_index++] = data;
                }
            } else if (command_index == 1) {
                if (data < 4 || data > sizeof(command) - 1) {
                    command_index = 0;
                    continue;
                } else {
                    command_length = data;
                    command[command_index++] = data;
                }
            } else {
                command[command_index++] = data;
                if (command_index == command_length) {
                    uint8_t checksum = 0;
                    for (uint8_t i = 0; i < command_length - 1; i++) {
                        checksum += command[i];
                    }
                    if (checksum == command[command_length - 1]) {
                        HandleCommand(command, command_length);
                    }
                    command_index = 0;
                }
            }

        }
    }
}

bool UARTRxTask_Create(void)
{
    RxQueue = xQueueCreate(UART_RX_QUEUE_LEN, sizeof(uint8_t));
    return RxQueue != NULL &&
        xTaskCreate(UARTReceiveTask, "UART1Receive", 256, NULL, 2, NULL) == pdPASS;
}

static void HandleCommand(const uint8_t *command, uint8_t command_length)
{
    /* 处理有效的命令 */
    for (uint8_t i = 2; i < command_length - 2; i++) {
        uint8_t led_id = command[i];
        uint8_t led_state = command[i + 1];
        LEDService_Set(led_id, led_state);
    }
}
