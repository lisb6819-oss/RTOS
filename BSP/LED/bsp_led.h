#ifndef BSP_LED_H
#define BSP_LED_H

#include <stdint.h>

#define BSP_LED_COUNT 2U

void BSP_LED_On(uint8_t id);
void BSP_LED_Off(uint8_t id);
void BSP_LED_Toggle(uint8_t id);
void BSP_LED_Write(uint8_t id, uint8_t state);

#endif
