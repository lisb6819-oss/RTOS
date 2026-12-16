#ifndef LED_TASK_H
#define LED_TASK_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "queue.h"
#include <stdbool.h>


extern QueueHandle_t LEDQueue;

/* 启动前设置两路 LED 的翻转间隔。 */
void LEDTask_SetBlink(uint32_t led0_ms, uint32_t led1_ms);

bool LEDTask_On(uint8_t id);
bool LEDTask_Off(uint8_t id);
bool LEDTask_Toggle(uint8_t id);
bool LEDTask_Set(uint8_t id, bool state);

#endif
