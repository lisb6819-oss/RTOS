#include "button_rtos.h"
#include "multi_button.h"
#include "FreeRTOS.h"
#include "task.h"

#define BUTTON_TASK_STACK_WORDS 128U
#define BUTTON_TASK_PRIORITY (tskIDLE_PRIORITY + 1U)

/* CubeMX may define configTICK_RATE_HZ with a TickType_t cast. */
typedef char ButtonScanRequiresWholeRtosTicks[
    (configTICK_RATE_HZ > 0U &&
     ((uint32_t)configTICK_RATE_HZ * TICKS_INTERVAL) % 1000U == 0U) ? 1 : -1];

typedef struct {
    Button driver;
    ButtonRtos_Config config;
} ButtonSlot;

static ButtonSlot slots[BUTTON_RTOS_MAX_BUTTONS];
static size_t button_count;

static uint8_t ReadPin(uint8_t id)
{
    const ButtonRtos_Config *config = &slots[id].config;
    return (uint8_t)(HAL_GPIO_ReadPin(config->port, config->pin) == GPIO_PIN_SET);
}

static void HandleEvent(Button *driver, void *user_data)
{
    const ButtonRtos_Config *config = user_data;
    ButtonRtos_Callback callback = NULL;

    switch (button_get_event(driver)) {
    case BTN_SINGLE_CLICK:
        callback = config->on_single_click;
        break;
    case BTN_DOUBLE_CLICK:
        callback = config->on_double_click;
        break;
    case BTN_LONG_PRESS_START:
        callback = config->on_long_press;
        break;
    default:
        break;
    }

    if (callback != NULL) {
        callback();
    }
}

static void ButtonTask(void *argument)
{
    (void)argument;

    for (size_t i = 0; i < button_count; ++i) {
        ButtonSlot *slot = &slots[i];
        button_init(&slot->driver, ReadPin,
                    (uint8_t)(slot->config.active_level == GPIO_PIN_SET), (uint8_t)i);
        button_attach(&slot->driver, BTN_SINGLE_CLICK, HandleEvent, &slot->config);
        button_attach(&slot->driver, BTN_DOUBLE_CLICK, HandleEvent, &slot->config);
        button_attach(&slot->driver, BTN_LONG_PRESS_START, HandleEvent, &slot->config);
        button_start(&slot->driver);
    }

    const TickType_t scan_ticks = pdMS_TO_TICKS(TICKS_INTERVAL);
    TickType_t wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&wake, scan_ticks);
        button_ticks();

        /* 调度延迟过大时，从当前 tick 重排，避免连续读取补齐历史采样。 */
        TickType_t now = xTaskGetTickCount();
        if ((TickType_t)(now - wake) >= scan_ticks) {
            wake = now;
        }
    }
}

HAL_StatusTypeDef ButtonRtos_Init(const ButtonRtos_Config *buttons, size_t count)
{
    if (button_count != 0U) {
        return HAL_BUSY;
    }
    if (buttons == NULL || count == 0U || count > BUTTON_RTOS_MAX_BUTTONS) {
        return HAL_ERROR;
    }

    for (size_t i = 0; i < count; ++i) {
        const ButtonRtos_Config *config = &buttons[i];
        const uint16_t pin = config->pin;
        if (config->port == NULL || pin == 0U || (pin & (pin - 1U)) != 0U ||
            (config->active_level != GPIO_PIN_RESET && config->active_level != GPIO_PIN_SET)) {
            return HAL_ERROR;
        }
        slots[i].config = *config;
    }

    button_count = count;
    if (xTaskCreate(ButtonTask, "Button", BUTTON_TASK_STACK_WORDS, NULL,
                    BUTTON_TASK_PRIORITY, NULL) != pdPASS) {
        button_count = 0U;
        return HAL_ERROR;
    }
    return HAL_OK;
}
