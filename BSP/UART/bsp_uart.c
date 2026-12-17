#include "bsp_uart.h"
#include "usart.h"

bool BSP_UART_Transmit(const uint8_t *data, uint16_t length)
{
    return HAL_UART_Transmit(&huart1, data, length, 100U) == HAL_OK;
}


static uint8_t rxdata;

static UART_RxCallback_t callback = NULL;

void BSP_UART_RegisterCallback(UART_RxCallback_t cb)
{
    callback = cb;
}

void BSP_UART_Receive_Start()
{
    HAL_UART_Receive_IT(&huart1, &rxdata, 1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
      callback(rxdata);
      BSP_UART_Receive_Start();
    }
}