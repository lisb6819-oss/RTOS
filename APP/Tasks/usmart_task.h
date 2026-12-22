#ifndef USMART_TASK_H
#define USMART_TASK_H

#include <stdbool.h>
#include "usmart_port.h"

typedef struct {
    char text[PARM_LEN + 1];
} USMARTLine;

bool USMARTTask_Create(void);

/* 任务上下文按值提交，队列满时立即返回 false。 */
bool USMARTTask_Submit(const USMARTLine *line);

#endif
