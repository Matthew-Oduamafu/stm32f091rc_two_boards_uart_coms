/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "uart_driver.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* Define this macro to make the board a SENDER, comment it out to make it a RECEIVER */
#define BOARD_IS_SENDER

#ifdef BOARD_IS_SENDER
    #define BOARD_NAME "SENDER"
#else
    #define BOARD_NAME "RECEIVER"
#endif

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart6;

/* USER CODE BEGIN PV */

UART_Driver_t uart2Driver;  // For serial monitor
UART_Driver_t uart6Driver;  // For board-to-board communication

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART6_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_USART2_UART_Init();
  MX_USART6_UART_Init();
  /* USER CODE BEGIN 2 */

  /* Initialize UART2 Driver (Serial Monitor) */
  if (UART_Driver_Init(&uart2Driver, &huart2) != UART_OK) {
    Error_Handler();
  }

  /* Initialize UART3 Driver (Board-to-Board Communication) */
  if (UART_Driver_Init(&uart6Driver, &huart6) != UART_OK) {
    Error_Handler();
  }

  /* Variables for main loop */
  uint32_t counter = 0;
  uint32_t msgCounter = 0;
  char msgBuffer[128];

  /* Send startup message to serial monitor */
  UART_Driver_TransmitString(&uart2Driver, "\r\n=================================\r\n");
  UART_Driver_TransmitString(&uart2Driver, "STM32 Board-to-Board Communication\r\n");
  UART_Driver_TransmitString(&uart2Driver, "=================================\r\n");
  sprintf(msgBuffer, "Board Role: %s\r\n", BOARD_NAME);
  UART_Driver_TransmitString(&uart2Driver, msgBuffer);
  UART_Driver_TransmitString(&uart2Driver, "USART2: Serial Monitor\r\n");
  UART_Driver_TransmitString(&uart2Driver, "USART6: Board-to-Board Comm\r\n");
  UART_Driver_TransmitString(&uart2Driver, "Ready!\r\n\r\n");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
#ifdef BOARD_IS_SENDER
        /* SENDER MODE: Send periodic messages via USART6 to receiver board */
        counter++;
        if (counter >= 500000) {  // Adjust timing as needed
            counter = 0;
            msgCounter++;

            // Prepare message to send to other board
            sprintf(msgBuffer, "[SENDER] Message #%u\r\n", (unsigned int)msgCounter);
            UART_Driver_TransmitString(&uart6Driver, msgBuffer);

            // Log to serial monitor
            sprintf(msgBuffer, "[TX-USART6] Sent: Message #%u\r\n", (unsigned int)msgCounter);
            UART_Driver_TransmitString(&uart2Driver, msgBuffer);
        }

        /* Check if receiver sent acknowledgment or response */
        uint16_t uart3Available = UART_Driver_Available(&uart6Driver);
        if (uart3Available > 0) {
            uint8_t rxBuffer[128];
            uint16_t bytesRead = 0;

            // Read available data
            uint16_t bytesToRead = (uart3Available > 127) ? 127 : uart3Available;

            if (UART_Driver_Receive(&uart6Driver, rxBuffer, bytesToRead, &bytesRead) == UART_OK) {
                // Null-terminate the received data
                rxBuffer[bytesRead] = '\0';

                // Log received response to serial monitor
                UART_Driver_TransmitString(&uart2Driver, "[RX-USART6] Response: ");
                UART_Driver_Transmit(&uart2Driver, rxBuffer, bytesRead);
            }
        }
#else
        /* RECEIVER MODE: Listen for messages and send acknowledgment */
        uint16_t uart3Available = UART_Driver_Available(&uart6Driver);
        if (uart3Available > 0) {
            uint8_t rxBuffer[128];
            uint16_t bytesRead = 0;

            // Read available data
            uint16_t bytesToRead = (uart3Available > 127) ? 127 : uart3Available;

            if (UART_Driver_Receive(&uart6Driver, rxBuffer, bytesToRead, &bytesRead) == UART_OK) {
                // Null-terminate the received data
                rxBuffer[bytesRead] = '\0';
                msgCounter++;

                // Log received data to serial monitor
                sprintf(msgBuffer, "[RX-USART6] Msg #%u: ", (unsigned int)msgCounter);
                UART_Driver_TransmitString(&uart2Driver, msgBuffer);
                UART_Driver_Transmit(&uart2Driver, rxBuffer, bytesRead);

                // Send acknowledgment back to sender
                sprintf(msgBuffer, "[RECEIVER] ACK #%u\r\n", (unsigned int)msgCounter);
                UART_Driver_TransmitString(&uart6Driver, msgBuffer);

                // Log acknowledgment to serial monitor
                sprintf(msgBuffer, "[TX-USART6] Sent ACK #%u\r\n", (unsigned int)msgCounter);
                UART_Driver_TransmitString(&uart2Driver, msgBuffer);
            }
        }
#endif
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART2;
  PeriphClkInit.Usart2ClockSelection = RCC_USART2CLKSOURCE_PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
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
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief USART6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART6_UART_Init(void)
{

  /* USER CODE BEGIN USART6_Init 0 */

  /* USER CODE END USART6_Init 0 */

  /* USER CODE BEGIN USART6_Init 1 */

  /* USER CODE END USART6_Init 1 */
  huart6.Instance = USART6;
  huart6.Init.BaudRate = 115200;
  huart6.Init.WordLength = UART_WORDLENGTH_8B;
  huart6.Init.StopBits = UART_STOPBITS_1;
  huart6.Init.Parity = UART_PARITY_NONE;
  huart6.Init.Mode = UART_MODE_TX_RX;
  huart6.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart6.Init.OverSampling = UART_OVERSAMPLING_16;
  huart6.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart6.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart6) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART6_Init 2 */

  /* USER CODE END USART6_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */


/**
 * @brief Rx Transfer completed callback.
 * @param huart: UART handle
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2) {
    UART_Driver_RxCpltCallback(&uart2Driver);
  }
  else if (huart->Instance == USART6) {
    UART_Driver_RxCpltCallback(&uart6Driver);
  }
}

/**
 * @brief Tx Transfer completed callback.
 * @param huart: UART handle
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2) {
    UART_Driver_TxCpltCallback(&uart2Driver);
  }
  else if (huart->Instance == USART6) {
    UART_Driver_TxCpltCallback(&uart6Driver);
  }
}

/**
 * @brief UART error callback.
 * @param huart: UART handle
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2) {
    UART_Driver_ErrorCallback(&uart2Driver);
  }
  else if (huart->Instance == USART6) {
    UART_Driver_ErrorCallback(&uart6Driver);
  }
}


int _write(int file, char *ptr, int len)
{
  (void)file;
  HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, HAL_MAX_DELAY);
  return len;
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
