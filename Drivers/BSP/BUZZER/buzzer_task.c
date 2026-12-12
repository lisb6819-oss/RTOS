#include "buzzer_task.h"
#include "FreeRTOS.h"
#include "semphr.h"


extern SemaphoreHandle_t xbuzzerSemaphore;
void Buzzer_Init(void)
{
  // Create a binary semaphore for buzzer control
  xbuzzerSemaphore = xSemaphoreCreateBinary();
  if (xbuzzerSemaphore == NULL)
  {
    Error_Handler();
  }
}


void Buzzer_Beep(void)
{
    // Give the semaphore to trigger the buzzer task
    xSemaphoreGive(xbuzzerSemaphore);
}
void vBuzzerTask(void *pvParameters)
{
    for (;;)
    {
        // Wait for the semaphore to be given
        if (xSemaphoreTake(xbuzzerSemaphore, portMAX_DELAY) == pdTRUE)
        {
        // Activate the buzzer
        HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
        vTaskDelay(pdMS_TO_TICKS(100)); // Buzzer on for 100 ms
        HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);
        }
    }
}

