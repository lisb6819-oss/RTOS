#include "app_main.h"

#include "uart_service.h"
#include "buzzer_service.h"

#include "input_task.h"
#include "uart_rx_task.h"
#include "usmart_task.h"
#include "display_task.h"

bool App_Init(void)
{
    /* 创建公共服务 */
    if (!UARTService_Init()) {
        return false;
    }

    if (!BuzzerService_Init()) {
        return false;
    }

    /* 创建应用任务 */
    if (!InputTask_Create()) {
        return false;
    }

    /* 先创建命令队列，再启动串口接收任务。 */
    if (!USMARTTask_Create()) {
        return false;
    }

    if (!UARTRxTask_Create()) {
        return false;
    }

    if (!DisplayTask_Create()) {
        return false;
    }

    return true;
}
