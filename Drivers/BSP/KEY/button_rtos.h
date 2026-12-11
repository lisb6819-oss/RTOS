#ifndef BUTTON_RTOS_H
#define BUTTON_RTOS_H

#include <stddef.h>
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BUTTON_RTOS_MAX_BUTTONS 4U

/* 回调在按键扫描任务中执行。保持简短，避免等待、延时或阻塞式串口发送。 */
typedef void (*ButtonRtos_Callback)(void);

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    GPIO_PinState active_level;
    ButtonRtos_Callback on_single_click;
    ButtonRtos_Callback on_double_click;
    ButtonRtos_Callback on_long_press;
} ButtonRtos_Config;

/*
 * 在 GPIO 初始化之后、FreeRTOS 调度器启动之前调用一次。
 * 驱动会复制配置数组。某个事件无需处理时，对应回调可以设为 NULL。
 * HAL_OK 表示成功，HAL_BUSY 表示已经初始化，HAL_ERROR 表示参数错误或任务创建失败。
 * 任务创建失败后可以重试。该函数用于启动阶段，由同一处代码调用。
 */
HAL_StatusTypeDef ButtonRtos_Init(const ButtonRtos_Config *buttons, size_t count);

#ifdef __cplusplus
}
#endif

#endif
