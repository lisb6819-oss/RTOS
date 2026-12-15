#ifndef TASK_INTERNAL_H
#define TASK_INTERNAL_H

#include <stdbool.h>

/* 仅供 Tasks_Init 在启动调度器前调用一次。 */
bool BuzzerTask_Create(void);
bool UARTTask_Create(void);
bool KeyTask_Create(void);
bool LEDTask_Create(void);
bool DisplayTask_Create(void);

#endif
