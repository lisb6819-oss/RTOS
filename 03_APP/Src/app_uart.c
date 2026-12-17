#include "app_uart.h"
#include "uart_task.h"
#include "led_task.h"


void APP_UARTcb(const uint8_t *command, uint8_t command_length)
{
        /* 处理有效的命令 */
     for(uint8_t i = 2;i < command_length - 2;i++)
     {
        uint8_t led_id = command[i];
       uint8_t led_state = command[i + 1];
        LEDTask_Set(led_id,led_state);
    }
}


void APP_UART_Init(void)
{
    TASK_UART_RegisterCallback(APP_UARTcb);

}
