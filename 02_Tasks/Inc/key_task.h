#ifndef KEY_TASK_H
#define KEY_TASK_H

typedef enum {
    KEY0_SINGLE, KEY0_DOUBLE, KEY0_LONG,
    KEY1_SINGLE, KEY1_DOUBLE, KEY1_LONG,
    KEY_UP_PRESSED
} KeyEvent;

/* 在 KeyTask_Create 前注册，回调只在事件分发任务中执行。 */
void KeyTask_Register(void (*handler)(KeyEvent));

#endif
