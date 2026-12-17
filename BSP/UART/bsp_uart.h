#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdbool.h>
#include <stdint.h>

typedef void (*UART_RxCallback_t)(uint8_t data);

bool BSP_UART_Transmit(const uint8_t *data, uint16_t length);

void BSP_UART_RegisterCallback(UART_RxCallback_t cb);

void BSP_UART_Receive_Start(void);

#endif
