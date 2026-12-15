#include "bsp_key.h"
#include "main.h"

static void (*volatile up_callback)(void);

uint8_t BSP_Key_Read(uint8_t id)
{
    switch (id) {
    case 0: return HAL_GPIO_ReadPin(KEY0_GPIO_Port, KEY0_Pin);
    case 1: return HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin);
    default: return GPIO_PIN_SET;
    }
}

void BSP_Key_RegisterUpISR(void (*callback)(void))
{
    up_callback = callback;
}

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    static uint32_t last_press;
    uint32_t now = HAL_GetTick();
    void (*callback)(void) = up_callback;

    if (pin == KEY_UP_Pin && callback != NULL && now - last_press > 150U) {
        last_press = now;
        callback();
    }
}
