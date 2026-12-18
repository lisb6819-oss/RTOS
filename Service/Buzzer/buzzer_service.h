#ifndef BUZZER_SERVICE_H
#define BUZZER_SERVICE_H

#include <stdbool.h>

bool BuzzerService_Init(void);

/* 任务上下文，已有待处理请求时合并提示。 */
void BuzzerService_Request(void);

#endif
