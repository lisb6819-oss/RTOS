#ifndef BSP_KEY_H
#define BSP_KEY_H

#include <stdint.h>

#define BSP_KEY_ACTIVE_LEVEL 0U

uint8_t BSP_Key_Read(uint8_t id);
/* 回调在 EXTI0 中断中执行。 */
void BSP_Key_RegisterUpISR(void (*callback)(void));

#endif
