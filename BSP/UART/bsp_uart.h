#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdbool.h>
#include <stdint.h>

bool BSP_UART_Transmit(const uint8_t *data, uint16_t length);

#endif
