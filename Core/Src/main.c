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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
#include <string.h>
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
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
char password[] = "1234";
char enteredPIN[5] = {0};

uint8_t pinIndex = 0;
uint8_t wrongAttempts = 0;

uint8_t isLockedOut = 0;

uint32_t lockoutStart = 0;
volatile uint8_t lcdFound = 0;
volatile uint8_t lcdAddress = 0;
volatile uint8_t lcdScanDone = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#define LCD_ADDR (0x27 << 1)

#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE    0x04
#define LCD_RS        0x01

void LCD_Write(uint8_t data)
{
    HAL_I2C_Master_Transmit(
        &hi2c1,
        LCD_ADDR,
        &data,
        1,
        100
    );
}

void LCD_Send4Bit(uint8_t data, uint8_t mode)
{
    uint8_t value = data | mode | LCD_BACKLIGHT;

    LCD_Write(value | LCD_ENABLE);
    HAL_Delay(1);

    LCD_Write(value & ~LCD_ENABLE);
    HAL_Delay(1);
}

void LCD_Send(uint8_t data, uint8_t mode)
{
    LCD_Send4Bit(data & 0xF0, mode);
    LCD_Send4Bit((data << 4) & 0xF0, mode);
}

void LCD_Command(uint8_t cmd)
{
    LCD_Send(cmd, 0);

    if (cmd == 0x01 || cmd == 0x02)
    {
        HAL_Delay(2);
    }
}

void LCD_Data(uint8_t data)
{
    LCD_Send(data, LCD_RS);
}

void LCD_Init(void)
{
    HAL_Delay(50);

    LCD_Send4Bit(0x30, 0);
    HAL_Delay(5);

    LCD_Send4Bit(0x30, 0);
    HAL_Delay(5);

    LCD_Send4Bit(0x30, 0);
    HAL_Delay(1);

    LCD_Send4Bit(0x20, 0);
    HAL_Delay(1);

    LCD_Command(0x28);  // 4-bit, 2 dong
    LCD_Command(0x0C);  // Bat man hinh
    LCD_Command(0x06);  // Tu dong tang con tro
    //LCD_Command(0x01);  // Xoa man hinh

    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    LCD_Command((row == 0 ? 0x80 : 0xC0) + col);
}

void LCD_Print(const char *str)
{
    while (*str)
    {
        LCD_Data((uint8_t)*str++);
    }
}

void LCD_ShowReady(void)
{
    LCD_Command(0x01);

    //LCD_SetCursor(0, 0);
    LCD_Print("ENTER PASSWORD");

    LCD_SetCursor(1, 0);
    LCD_Print("PIN: ");
}

void LCD_ShowPIN(void)
{
    LCD_SetCursor(1, 0);
    LCD_Print("PIN:            ");

    LCD_SetCursor(1, 5);

    for (uint8_t i = 0; i < pinIndex; i++)
    {
        LCD_Data('*');
    }
}


// =====================================
// SERVO SG90
// =====================================

void Servo_SetAngle(uint8_t angle)
{
    uint32_t pulse;

    if (angle == 0)
    {
        pulse = 1000;
    }
    else if (angle == 90)
    {
        pulse = 1550;
    }
    else
    {
        pulse = 1000 + ((uint32_t)angle * 1000 / 180);
    }

    __HAL_TIM_SET_COMPARE(
        &htim2,
        TIM_CHANNEL_3,
        pulse
    );
}


// =====================================
// BUZZER 5V QUA TRANSISTOR S8050
// =====================================

void Buzzer_Set(uint8_t on)
{
    HAL_GPIO_WritePin(
        GPIOA,
        GPIO_PIN_7,
        on ? GPIO_PIN_SET : GPIO_PIN_RESET
    );
}

// Tao dao dong cho coi
// 700 la gia tri da thu thanh cong
void Buzzer_ToneCycle(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);

    for (volatile int i = 0; i < 1000; i++)
    {
    }

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);

    for (volatile int i = 0; i < 1000; i++)
    {
    }
}


// =====================================
// KEYPAD 4x4
// =====================================

GPIO_TypeDef *rowPorts[4] = {
    GPIOA, GPIOB, GPIOB, GPIOB
};

uint16_t rowPins[4] = {
    GPIO_PIN_10,
    GPIO_PIN_3,
    GPIO_PIN_5,
    GPIO_PIN_4
};

GPIO_TypeDef *colPorts[4] = {
    GPIOA, GPIOA, GPIOC, GPIOB
};

uint16_t colPins[4] = {
    GPIO_PIN_8,
    GPIO_PIN_9,
    GPIO_PIN_7,
    GPIO_PIN_6
};

char keyMap[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

char Keypad_Read(void)
{
    for (int r = 0; r < 4; r++)
    {
        // Tat ca hang HIGH
        for (int i = 0; i < 4; i++)
        {
            HAL_GPIO_WritePin(
                rowPorts[i],
                rowPins[i],
                GPIO_PIN_SET
            );
        }

        // Hang dang quet LOW
        HAL_GPIO_WritePin(
            rowPorts[r],
            rowPins[r],
            GPIO_PIN_RESET
        );

        for (int c = 0; c < 4; c++)
        {
            if (HAL_GPIO_ReadPin(
                    colPorts[c],
                    colPins[c]) == GPIO_PIN_RESET)
            {
                HAL_Delay(20);

                if (HAL_GPIO_ReadPin(
                        colPorts[c],
                        colPins[c]) == GPIO_PIN_RESET)
                {
                    while (HAL_GPIO_ReadPin(
                               colPorts[c],
                               colPins[c]) == GPIO_PIN_RESET)
                    {
                        HAL_Delay(1);
                    }

                    HAL_Delay(20);

                    return keyMap[r][c];
                }
            }
        }
    }

    return 0;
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
  MX_TIM2_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  // Khoi dong PWM Servo
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);

  // Dong cua
  Servo_SetAngle(0);

  // Tat coi
  Buzzer_Set(0);

  // Khoi tao LCD
  LCD_Init();

  // Hien thi man hinh cho
  LCD_ShowReady();
  for (uint8_t addr = 0x08; addr <= 0x77; addr++)
  {
      if (HAL_I2C_IsDeviceReady(&hi2c1, addr << 1, 2, 20) == HAL_OK)
      {
          lcdFound = 1;
          lcdAddress = addr;
          break;
      }
  }

  lcdScanDone = 1;
  char uartMsg[80];

  if (lcdFound == 1)
  {
      snprintf(uartMsg, sizeof(uartMsg),
               "LCD FOUND: 0x%02X\r\n", lcdAddress);
  }
  else
  {
      snprintf(uartMsg, sizeof(uartMsg),
               "NO I2C DEVICE FOUND\r\n");
  }

  HAL_UART_Transmit(&huart2,
                    (uint8_t *)uartMsg,
                    (uint16_t)strlen(uartMsg),
                    1000);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  if (isLockedOut == 1)
	      {
	          uint32_t elapsed = HAL_GetTick() - lockoutStart;

	          if (elapsed < 30000U)
	          {
	              // Chi phat am khi dang bi khoa
	              Buzzer_ToneCycle();
	              continue;
	          }
	          else
	          {
	              // Het 30 giay
	              isLockedOut = 0;
	              wrongAttempts = 0;
	              LCD_ShowReady();
	              Buzzer_Set(0);
	          }
	      }

	      // 2. Doc ban phim
	      char key = Keypad_Read();

	      if (key != 0)
	      {
	          if (key == '*')
	          {
	              pinIndex = 0;
	              memset(enteredPIN, 0, sizeof(enteredPIN));
	              LCD_ShowReady();
	          }
	          else if (key == '#')
	          {
	              enteredPIN[pinIndex] = '\0';

	              if (strcmp(enteredPIN, password) == 0)
	              {
	                  // DUNG MAT KHAU
	                  wrongAttempts = 0;
	                  Buzzer_Set(0);
	                  LCD_Command(0x01);
	                  HAL_Delay(2);
	                  LCD_SetCursor(0, 0);
	                  LCD_Print("RIGHT");
	                  Servo_SetAngle(90);
	                  HAL_Delay(5000);
	                  Servo_SetAngle(0);
	              }
	              else
	              {
	                  // SAI MAT KHAU
	                  wrongAttempts++;
	                  if (wrongAttempts < 3)
	                  {
	                      LCD_Command(0x01);
	                      HAL_Delay(2);
	                      LCD_SetCursor(0, 0);
	                      LCD_Print("WRONG");
	                      HAL_Delay(1500);
	                  }
	                  if (wrongAttempts >= 3)
	                  {
	                      isLockedOut = 1;
	                      lockoutStart = HAL_GetTick();
	                      LCD_Command(0x01);
	                      LCD_Command(0x01);
	                          HAL_Delay(2);
	                          LCD_SetCursor(0, 0);
	                          LCD_Print("BLOCK 30S");
	                  }
	              }

	              pinIndex = 0;
	              memset(enteredPIN, 0, sizeof(enteredPIN));
	              if (!isLockedOut) LCD_ShowReady();
	          }
	          else if (key >= '0' && key <= '9')
	          {
	              if (pinIndex < 4)
	              {
	                  enteredPIN[pinIndex] = key;
	                  pinIndex++;
	                  LCD_ShowPIN();
	              }

	          }
	      }

	      HAL_Delay(10);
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 83;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 19999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 1500;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LD2_Pin|Buzzer_Pin|GPIO_PIN_10, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD2_Pin Buzzer_Pin PA10 */
  GPIO_InitStruct.Pin = LD2_Pin|Buzzer_Pin|GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PC7 */
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PA8 PA9 */
  GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB3 PB4 PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB6 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
