#ifndef TASK_CREATE_H
#define TASK_CREATE_H

#include <stdbool.h>

/* 由 main 在启动调度器前各调用一次。 */
bool BuzzerTask_Create(void);
bool UARTTask_Create(void);
bool KeyTask_Create(void);
bool LEDTask_Create(void);
bool DisplayTask_Create(void);

#endif
