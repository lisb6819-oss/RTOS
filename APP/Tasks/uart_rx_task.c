#include "uart_rx_task.h"
#include "usmart_task.h"
#include "led_service.h"
#include "buzzer_service.h"
#include "uart_service.h"
#include "bsp_uart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>

#define UART_RX_QUEUE_LEN 256
#define UART_FRAME_TIMEOUT pdMS_TO_TICKS(100U)
#define USMART_PREFIX '@'

static QueueHandle_t RxQueue;
static volatile uint32_t rx_drops;
static volatile uint32_t line_drops;

static void HandleHexCommand(const uint8_t *command, uint8_t command_length);
static void HandleTextCommand(const char *command);

static void UARTRxTask_Callback(uint8_t data)
{
    BaseType_t task_woken = pdFALSE;

    if (xQueueSendFromISR(RxQueue, &data, &task_woken) != pdPASS) {
        ++rx_drops;
    }
    portYIELD_FROM_ISR(task_woken);
}

static void UARTReceiveTask(void *argument)
{
    (void)argument;
    uint8_t data;
    uint8_t command[30];
    uint8_t command_index = 0;
    uint8_t command_length = 0;
    USMARTLine line = {0};
    size_t used = 0;
    bool is_usmart = false;
    bool discard = false;
    bool recovering = false;
    uint32_t seen_drops = 0;

    BSP_UART_RegisterCallback(UARTRxTask_Callback);
    BSP_UART_Receive_Start();

    for (;;) {
        /* 二进制残包和丢字节恢复使用字节间超时，手工输入文本允许停顿。 */
        TickType_t wait = (command_index || recovering) ? UART_FRAME_TIMEOUT : portMAX_DELAY;
        if (xQueueReceive(RxQueue, &data, wait) != pdPASS) {
            command_index = 0;
            recovering = false;
            continue;
        }

        if (seen_drops != rx_drops) {
            /* 已经丢字节，清除积压数据，避免把断开的命令拼接执行。 */
            seen_drops = rx_drops;
            xQueueReset(RxQueue);
            command_index = 0;
            used = 0;
            is_usmart = false;
            discard = false;
            recovering = true;
            continue;
        }
        if (recovering) {
            recovering = data != '\r' && data != '\n';
            continue;
        }

        /* 进入二进制帧后，帧头、回车和换行也都是普通数据。 */
        if (command_index != 0) {
            if (command_index == 1) {
                if (data < 4 || data > sizeof(command) - 1) {
                    command_index = 0;
                    continue;
                }
                command_length = data;
            }
            command[command_index++] = data;
            if (command_index == command_length) {
                uint8_t checksum = 0;
                for (uint8_t i = 0; i < command_length - 1; ++i) {
                    checksum += command[i];
                }
                if (checksum == command[command_length - 1]) {
                    HandleHexCommand(command, command_length);
                }
                command_index = 0;
            }
            continue;
        }

        if (data == '\r' || data == '\n') {
            if (!discard && used != 0) {
                line.text[used] = '\0';
                if (!is_usmart) {
                    HandleTextCommand(line.text);
                } else if (!USMARTTask_Submit(&line)) {
                    ++line_drops;
                }
            }
            used = 0;
            is_usmart = false;
            discard = false;
        } else if (!discard && !is_usmart && used == 0 && data == 0xAA) {
            command[command_index++] = data;
        } else if (!discard && !is_usmart && used == 0 && data == USMART_PREFIX) {
            /* 只消费行首的 @，保留完整的 PARM_LEN 字节给调试命令。 */
            is_usmart = true;
        } else if (!discard && data >= 0x20 && data <= 0x7E) {
            if (used < PARM_LEN) {
                line.text[used++] = (char)data;
            } else {
                /* 超长时连同行尾一起丢弃，不能执行截断的前缀。 */
                discard = true;
                ++line_drops;
            }
        } else if (!discard && (used != 0 || is_usmart)) {
            discard = true;
            ++line_drops;
        }
    }
}

bool UARTRxTask_Create(void)
{
    RxQueue = xQueueCreate(UART_RX_QUEUE_LEN, sizeof(uint8_t));
    return RxQueue != NULL &&
        xTaskCreate(UARTReceiveTask, "UART1Receive", 512, NULL, 2, NULL) == pdPASS;
}

/* 在接收任务中只处理耗时短的指令，耗时操作交给对应任务。 */
static void HandleTextCommand(const char *command)
{
    if (strcmp(command, "LED0_ON") == 0) {
        LEDService_On(0);
    } else if (strcmp(command, "LED0_OFF") == 0) {
        LEDService_Off(0);
    } else if (strcmp(command, "LED1_ON") == 0) {
        LEDService_On(1);
    } else if (strcmp(command, "LED1_OFF") == 0) {
        LEDService_Off(1);
    } else if (strcmp(command, "BEEP") == 0) {
        BuzzerService_Request();
    } else {
        (void)UARTService_Send("Unknown command\r\n");
    }
}

static void HandleHexCommand(const uint8_t *command, uint8_t command_length)
{
    /* 去掉帧头、长度和校验和后，每组必须是完整的编号和状态。 */
    if ((command_length - 3U) % 2U != 0U) {
        return;
    }
    for (uint8_t i = 2; i < command_length - 2; i += 2) {
        uint8_t led_id = command[i];
        uint8_t led_state = command[i + 1];
        LEDService_Set(led_id, led_state);
    }
}
