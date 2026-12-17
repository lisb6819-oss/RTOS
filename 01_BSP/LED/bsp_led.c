#include "bsp_led.h"
#include "main.h"

static const struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} leds[BSP_LED_COUNT] = {
    {LED0_GPIO_Port, LED0_Pin},
    {LED1_GPIO_Port, LED1_Pin}
};

void BSP_LED_On(uint8_t id)
{
    if (id < BSP_LED_COUNT) {
        HAL_GPIO_WritePin(leds[id].port, leds[id].pin, GPIO_PIN_RESET);
    }
}

void BSP_LED_Off(uint8_t id)
{
    if (id < BSP_LED_COUNT) {
        HAL_GPIO_WritePin(leds[id].port, leds[id].pin, GPIO_PIN_SET);
    }
}

void BSP_LED_Toggle(uint8_t id)
{
    if (id < BSP_LED_COUNT) {
        HAL_GPIO_TogglePin(leds[id].port, leds[id].pin);
    }
}

void BSP_LED_Write(uint8_t id, uint8_t state)
{
    if (id < BSP_LED_COUNT) {
        HAL_GPIO_WritePin(leds[id].port, leds[id].pin,
                          state ? GPIO_PIN_RESET : GPIO_PIN_SET);
    }
}