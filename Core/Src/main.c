/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOS.h"
#include "button_rtos.h"
#include "stm32f103xe.h"
#include "stm32f1xx_hal_gpio.h"
#include "task.h"
#include <string.h>
#include "buzzer_task.h"
#include "lcd_task.h"
#include "semphr.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
GPIO_TypeDef *LED_GPIOX;
uint16_t LED_Pin;
uint32_t Period;
} LEDBlinkInfoTypeDef;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// LED0的闪灯信息,PC3,周期1000ms
static const LEDBlinkInfoTypeDef led0BlinkInfo = { .LED_GPIOX = GPIOB, .LED_Pin = GPIO_PIN_5, .Period = 1000 };
// LED1的闪灯信息,PC1,周期200ms
static const LEDBlinkInfoTypeDef led1BlinkInfo = {.LED_GPIOX = GPIOE, .LED_Pin = GPIO_PIN_5, .Period = 200 };

volatile SemaphoreHandle_t xbuzzerSemaphore;
SemaphoreHandle_t xsemaphercar;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* Inspect in the debugger: 0 = none, 1 = single, 2 = double, 3 = long. */
static volatile uint32_t key0_event;
static volatile uint32_t key1_event;

static void SendKeyMessage(const char *message)
{
  /* Keep the blocking send short because it runs in the scan task. */
  (void)HAL_UART_Transmit(&huart1, (const uint8_t *)message, (uint16_t)strlen(message), 5U);
}

static void Key0SingleClick(void)
{
  key0_event = 1U;
  xSemaphoreGive(xbuzzerSemaphore);
  SendKeyMessage("KEY0 single\r\n");
  static uint8_t state = 0;
  if (state == 0)
  {
    if (xSemaphoreTake(xsemaphercar, 0) == pdTRUE)
    {
      show_string(1,1,"carA in   ");
      state = 1;
    }
    else
    {
      show_string(1,1,"carA no in");
      state = 0;
    }
  }
  else
  {
    show_string(1,1,"carA out   ");
    xSemaphoreGive(xsemaphercar);
    state = 0;
  }
}

static void Key0DoubleClick(void)
{
  key0_event = 2U;
  Buzzer_Beep();
  SendKeyMessage("KEY0 double\r\n");
}

static void Key0LongPress(void)
{
  key0_event = 3U;
  Buzzer_Beep();
  SendKeyMessage("KEY0 long\r\n");
  static uint8_t state = 0;
  if (state == 0)
  {
    if (xSemaphoreTake(xsemaphercar, 0) == pdTRUE)
    {
      show_string(2,1,"carB in   ");
      state = 1;
    }
    else
    {
      show_string(2,1,"carB no in");
      state = 0;
    }
  }
  else
  {
    show_string(2,1,"carB out   ");
    xSemaphoreGive(xsemaphercar);
    state = 0;
  }
}

static void Key1SingleClick(void)
{
  key1_event = 1U;
  Buzzer_Beep();
  SendKeyMessage("KEY1 single\r\n");
  static uint8_t state = 0;
  if (state == 0)
  {
    if (xSemaphoreTake(xsemaphercar, 0) == pdTRUE)
    {
      show_string(3,1,"carC in   ");
      state = 1;
    }
    else
    {
      show_string(3,1,"carC no in");
      state = 0;
    }
  }
  else
  {
    show_string(3,1,"carC out   ");
    xSemaphoreGive(xsemaphercar);
    state = 0;
  }
}

static void Key1DoubleClick(void)
{
  key1_event = 2U;
  Buzzer_Beep();
  SendKeyMessage("KEY1 double\r\n");
}

static void Key1LongPress(void)
{
  key1_event = 3U;
  Buzzer_Beep();
  SendKeyMessage("KEY1 long\r\n");
  static uint8_t state = 0;
  if (state == 0)
  {
    if (xSemaphoreTake(xsemaphercar, 0) == pdTRUE)
    {
      show_string(4,1,"carD in   ");
      state = 1;
    }
    else
    {
      show_string(4,1,"carD no in");
      state = 0;
    }
  }
  else
  {
    show_string(4,1,"carD out   ");
    xSemaphoreGive(xsemaphercar);
    state = 0;
  }
}

static const ButtonRtos_Config key_configs[] = {
  {
    .port = KEY0_GPIO_Port,
    .pin = KEY0_Pin,
    .active_level = GPIO_PIN_RESET,
    .on_single_click = Key0SingleClick,
    .on_double_click = Key0DoubleClick,
    .on_long_press = Key0LongPress,
  },
  {
    .port = KEY1_GPIO_Port,
    .pin = KEY1_Pin,
    .active_level = GPIO_PIN_RESET,
    .on_single_click = Key1SingleClick,
    .on_double_click = Key1DoubleClick,
    .on_long_press = Key1LongPress,
  },
};

void vLEDTask(void *pvParameters)
{
  const LEDBlinkInfoTypeDef *pLEDInfo = (const LEDBlinkInfoTypeDef *)pvParameters;

  for(;;)
  {
    HAL_GPIO_TogglePin(pLEDInfo->LED_GPIOX, pLEDInfo->LED_Pin);
    vTaskDelay(pdMS_TO_TICKS(pLEDInfo->Period));
  }
}


void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    static uint32_t debounceTime = 0;
    uint32_t now = HAL_GetTick();
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

  if (GPIO_Pin == KEY_UP_Pin && (now - debounceTime) > 150)
  {
    xSemaphoreGiveFromISR(xbuzzerSemaphore, &xHigherPriorityTaskWoken);
    HAL_UART_Transmit(&huart1, (const uint8_t *)"KEY_UP pressed\r\n", (uint16_t)strlen("KEY_UP pressed\r\n"), 5U);
    debounceTime = now;
  }
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

}


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */
  ST7789_Init();
  ST7789_Fill_Color(WHITE);

  if (ButtonRtos_Init(key_configs, sizeof(key_configs) / sizeof(key_configs[0])) != HAL_OK)
  {
    Error_Handler();
  }
  Buzzer_Init();
  xTaskCreate(vBuzzerTask, "Buzzer", 128, NULL, 1, NULL);
  xTaskCreate(vLEDTask, "LED0", 128, (void *)&(led0BlinkInfo), 1, NULL);
  xTaskCreate(vLEDTask, "LED1", 128, (void *)&(led1BlinkInfo), 1, NULL);


  xsemaphercar = xSemaphoreCreateCounting(3, 3);

  vTaskStartScheduler();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
