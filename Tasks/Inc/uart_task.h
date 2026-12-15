#ifndef UART_TASK_H
#define UART_TASK_H

#include <stddef.h>

#define UART_MAX_BYTES 64U

typedef enum {
    UART_QUEUED,
    UART_INVALID,
    UART_TOO_LONG,
    UART_NOT_READY,
    UART_QUEUE_FULL
} UART_Result;

/* 只在任务中调用。返回 UART_QUEUED 表示已复制，实际发送由守门员完成。 */
UART_Result UART_RTOS_Send(const void *data, size_t length);

#endif
