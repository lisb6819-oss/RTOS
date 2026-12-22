#ifndef UART_SERVICE_H
#define UART_SERVICE_H

#include <stdbool.h>
#include "FreeRTOS.h"

#define UART_MAX_BYTES 64U

typedef enum {
    UART_QUEUED,
    UART_INVALID,
    UART_TOO_LONG,
    UART_NOT_READY,
    UART_QUEUE_FULL
} UART_Result;

bool UARTService_Init(void);

/* 只在任务中调用。返回 UART_QUEUED 表示已复制，实际发送由守门员完成。 */
UART_Result UARTService_Send(const char *message);

/* 仅任务调用，wait 为等待队列空位的 tick 数，入队后可复用原缓冲区。 */
UART_Result UARTService_SendWait(const char *message, TickType_t wait);

#endif
