#include "bsp_uart.h"
#include "usart.h"

bool BSP_UART_Transmit(const uint8_t *data, uint16_t length)
{
    return HAL_UART_Transmit(&huart1, data, length, 100U) == HAL_OK;
}
