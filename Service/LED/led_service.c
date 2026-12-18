#include "led_service.h"
#include "bsp_led.h"

#include "FreeRTOS.h"
#include "task.h"

bool LEDService_Set(uint8_t id, bool state)
{
    if (id >= BSP_LED_COUNT) {
        return false;
    }

    taskENTER_CRITICAL();

    BSP_LED_Write(id, state);

    taskEXIT_CRITICAL();

    return true;
}

bool LEDService_On(uint8_t id)
{
    return LEDService_Set(id, true);
}

bool LEDService_Off(uint8_t id)
{
    return LEDService_Set(id, false);
}

bool LEDService_Toggle(uint8_t id)
{
    if (id >= BSP_LED_COUNT) {
        return false;
    }

    taskENTER_CRITICAL();

    BSP_LED_Toggle(id);

    taskEXIT_CRITICAL();

    return true;
}