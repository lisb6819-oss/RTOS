#include "task_init.h"
#include "task_internal.h"

bool Tasks_Init(void)
{
    return UARTTask_Create() && BuzzerTask_Create() && LEDTask_Create()
        && DisplayTask_Create() && KeyTask_Create();
}
