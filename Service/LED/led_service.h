#ifndef LED_SERVICE_H
#define LED_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

/* 以下接口仅在任务上下文中调用 */
bool LEDService_On(uint8_t id);

bool LEDService_Off(uint8_t id);

bool LEDService_Toggle(uint8_t id);

bool LEDService_Set(uint8_t id, bool state);

#endif