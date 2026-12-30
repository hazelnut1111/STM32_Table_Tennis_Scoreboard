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
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "ssd1315.h"
#include "seven_segment.h"
#include "button.h"
#include "scoreboard.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
//私有變數
// 雙方目前比分
/*static uint8_t scoreA = 0;
static uint8_t scoreB = 0;*/

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
// 更新桌球計分器 OLED 介面
void Scoreboard_UpdateOLED(uint8_t game,
                           uint8_t winsA,
                           uint8_t winsB,
                           const char *status);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void I2C_Scan(void)
{
  char msg[64];

  for (uint8_t addr = 0x08; addr <= 0x77; addr++)
  {
    if (HAL_I2C_IsDeviceReady(&hi2c1,
                             addr << 1,
                             1, 10) == HAL_OK)
    {
      sprintf(msg, "Device found: 0x%02X\r\n",
              (unsigned int)addr);

      HAL_UART_Transmit(&huart1,
                        (uint8_t *)msg,
                        strlen(msg),
                        100);
    }
  }
}
// 更新桌球計分器 OLED 介面
void Scoreboard_UpdateOLED(uint8_t game,
                           uint8_t winsA,
                           uint8_t winsB,
                           const char *status)
{
  char text[16];

  // 清除畫面緩衝區
  SSD1315_Fill(0x00);

  // 顯示標題
  SSD1315_DrawString(28, 0, "TABLE TENNIS");

  // 顯示目前局數
  snprintf(text, sizeof(text), "GAME %u", (unsigned int)game);
  SSD1315_DrawString(46, 10, text);

  // 繪製分隔線
  SSD1315_DrawHLine(0, 20, 128);
  SSD1315_DrawVLine(63, 21, 30);
  SSD1315_DrawHLine(0, 51, 128);

  // 顯示玩家名稱
  SSD1315_DrawString(8, 25, "PLAYER A");
  SSD1315_DrawString(72, 25, "PLAYER B");

  // 顯示玩家 A 勝局數
  snprintf(text, sizeof(text), "%u", (unsigned int)winsA);
  SSD1315_DrawString(29, 39, text);

  // 顯示玩家 B 勝局數
  snprintf(text, sizeof(text), "%u", (unsigned int)winsB);
  SSD1315_DrawString(93, 39, text);

  // 計算狀態文字寬度與置中位置
  uint8_t status_width = strlen(status) * 6;
  uint8_t status_x = (128 - status_width) / 2;

  // 顯示比賽狀態
  SSD1315_DrawString(status_x, 56, status);

  // 更新 OLED
  SSD1315_UpdateScreen();
}
// 將比賽狀態轉換為顯示文字
static const char *Scoreboard_GetStatusText(Scoreboard_Data data)
{
  switch (data.state)
  {
    case MATCH_READY:
      return "READY";

    case MATCH_PLAYING:
      return "PLAYING";

    case GAME_OVER:
      return (data.scoreA > data.scoreB)
             ? "A WINS GAME" : "B WINS GAME";

    case MATCH_OVER:
      return (data.winsA > data.winsB)
             ? "A WINS MATCH" : "B WINS MATCH";

    default:
      return "UNKNOWN";
  }
}
// 根據比賽資料更新顯示器
static void Scoreboard_UpdateDisplay(Scoreboard_Data previous,
                                     Scoreboard_Data current)
{
  // 比分改變時，更新七段顯示器
  if (previous.scoreA != current.scoreA ||
      previous.scoreB != current.scoreB)
  {
    SevenSegment_SetScore(
        current.scoreA > 99 ? 99 : current.scoreA,
        current.scoreB > 99 ? 99 : current.scoreB
    );
  }

  // 局數、勝局數或狀態改變時，更新 OLED
  if (previous.game != current.game ||
      previous.winsA != current.winsA ||
      previous.winsB != current.winsB ||
      previous.state != current.state)
  {
    Scoreboard_UpdateOLED(
        current.game,
        current.winsA,
        current.winsB,
        Scoreboard_GetStatusText(current)
    );
  }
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
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  // 初始化按鍵模組
  Button_Init();
  // 初始化整場比賽
  Scoreboard_Init();

  I2C_Scan();

  SSD1315_Init();

  // 取得初始比賽資料
  Scoreboard_Data data = Scoreboard_GetData();

  // 初始化雙方比分
  SevenSegment_SetScore(data.scoreA, data.scoreB);

  // 初始化 OLED 畫面
  Scoreboard_UpdateOLED(
      data.game,
      data.winsA,
      data.winsB,
      Scoreboard_GetStatusText(data)
  );

  // 啟動 TIM2 週期中斷，每 1ms 掃描一個位數
  HAL_TIM_Base_Start_IT(&htim2);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    // PNP 導通，Segment 亮起
    /*HAL_GPIO_WritePin(DIG1_GPIO_Port, DIG1_Pin, GPIO_PIN_RESET);
    HAL_Delay(500);

    // PNP 截止，Segment 熄滅
    HAL_GPIO_WritePin(DIG1_GPIO_Port, DIG1_Pin, GPIO_PIN_SET);
    HAL_Delay(500);*/
    // 先關閉所有 Digit
    /*HAL_GPIO_WritePin(DIG1_GPIO_Port, DIG1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(DIG2_GPIO_Port, DIG2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(DIG3_GPIO_Port, DIG3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(DIG4_GPIO_Port, DIG4_Pin, GPIO_PIN_RESET);

    // 啟用所有 Segment，顯示數字 8
    HAL_GPIO_WritePin(SEG_A_GPIO_Port, SEG_A_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEG_B_GPIO_Port, SEG_B_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEG_C_GPIO_Port, SEG_C_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEG_D_GPIO_Port, SEG_D_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEG_E_GPIO_Port, SEG_E_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEG_F_GPIO_Port, SEG_F_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEG_G_GPIO_Port, SEG_G_Pin, GPIO_PIN_RESET);

    // 第一位數
    HAL_GPIO_WritePin(DIG1_GPIO_Port, DIG1_Pin, GPIO_PIN_SET);
    HAL_Delay(500);
    HAL_GPIO_WritePin(DIG1_GPIO_Port, DIG1_Pin, GPIO_PIN_RESET);

    // 第二位數
    HAL_GPIO_WritePin(DIG2_GPIO_Port, DIG2_Pin, GPIO_PIN_SET);
    HAL_Delay(500);
    HAL_GPIO_WritePin(DIG2_GPIO_Port, DIG2_Pin, GPIO_PIN_RESET);

    // 第三位數
    HAL_GPIO_WritePin(DIG3_GPIO_Port, DIG3_Pin, GPIO_PIN_SET);
    HAL_Delay(500);
    HAL_GPIO_WritePin(DIG3_GPIO_Port, DIG3_Pin, GPIO_PIN_RESET);

    // 第四位數
    HAL_GPIO_WritePin(DIG4_GPIO_Port, DIG4_Pin, GPIO_PIN_SET);
    HAL_Delay(500);
    HAL_GPIO_WritePin(DIG4_GPIO_Port, DIG4_Pin, GPIO_PIN_RESET);*/
    // 處理所有按鍵的防彈跳

    Button_Process();

    // A 按鍵：Player A 加分
    if (Button_GetEvent(BUTTON_A))
    {
      Scoreboard_AddPointA();
    }

    // B 按鍵：Player B 加分
    if (Button_GetEvent(BUTTON_B))
    {
      Scoreboard_AddPointB();
    }

    // C 按鍵：開始下一局
    if (Button_GetEvent(BUTTON_C))
    {
      Scoreboard_NextGame();
    }

    // 取得最新比賽資料
    Scoreboard_Data current = Scoreboard_GetData();

    // 比較新舊資料，更新顯示器
    Scoreboard_UpdateDisplay(data, current);

    // 保存最新資料，供下一次比較
    data = current;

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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

// TIM2 週期中斷回呼函式
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2)
  {
    SevenSegment_Scan();
  }
}

// 按鍵外部中斷回呼函式
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  Button_EXTI(GPIO_Pin);
}

/* USER CODE END 4 */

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
