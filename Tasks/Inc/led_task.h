#ifndef LED_TASK_H
#define LED_TASK_H

#include <stdint.h>

/* 启动前设置两路 LED 的翻转间隔。 */
void LEDTask_SetBlink(uint32_t led0_ms, uint32_t led1_ms);

#endif
