#ifndef UART_TASK_H
#define UART_TASK_H

#include <stdint.h>

#define UART_MAX_BYTES 64U

typedef enum {
    UART_QUEUED,
    UART_INVALID,
    UART_TOO_LONG,
    UART_NOT_READY,
    UART_QUEUE_FULL
} UART_Result;

/* 只在任务中调用。返回 UART_QUEUED 表示已复制，实际发送由守门员完成。 */
UART_Result UART_RTOS_Send(const char *message);

typedef void (*UART_ProcessCallback_t)(const uint8_t *command, uint8_t command_length);
void TASK_UART_RegisterCallback(UART_ProcessCallback_t cb);

#endif
