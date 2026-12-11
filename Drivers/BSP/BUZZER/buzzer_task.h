#ifndef BUZZER_TASK_H
#define BUZZER_TASK_H

#include "main.h"

void Buzzer_Init(void);
void Buzzer_Beep(void);
void vBuzzerTask(void *pvParameters);

#endif // BUZZER_TASK_H