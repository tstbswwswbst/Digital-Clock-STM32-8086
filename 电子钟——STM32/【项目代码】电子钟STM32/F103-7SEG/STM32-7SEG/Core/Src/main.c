/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "string.h"
#include <stdbool.h>
#include <stdio.h>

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
//数码管显示数组
uint8_t seg[10]={0xc0,0xf9,0xa4,0xb0,0x99,0x92,0x82,0xf8,0x80,0x90};
uint8_t hours = 0;
uint8_t minutes = 0;
uint8_t seconds = 0;

uint8_t current_digit = 0;
uint8_t tx_data[500]= "Please set your alarm:\r\n";
uint8_t rx_data[6];
uint8_t tx_dataend[500]= "\r\nYour alarm is set;\r\n";

uint8_t alarm_hours = 0;
uint8_t alarm_minutes = 0;
uint8_t alarm_seconds = 10;
uint8_t selected_unit = 0; // 0表示秒,1表示分,2表示时

bool alarm_set = true; // 1 represent 设置闹钟
bool is_timer_running = false; // 计时状态标志
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void Check_Alarm(void);
void delay(uint32_t x);
void display_time(void);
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
  MX_TIM1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
	HAL_TIM_Base_Start_IT(&htim1);  // TIM1实现1s
	HAL_UART_Transmit(&huart1, (uint8_t *)tx_data, strlen((char *)tx_data), 100);//发送字符串
	HAL_UART_Receive_IT(&huart1, rx_data, 6);//设置接收字符	

	//Update_Display();
	//display_time();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		display_time(); 
		if (is_timer_running == true ){
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7,0); //亮灯白
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,1); //灭灯黄
		}
		if (is_timer_running == false ){
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7,1); //亮灯白
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,0); //灭灯黄
		}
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
/* USART串口接收完回调函数 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
		HAL_UART_Transmit(&huart1, rx_data, 6, 100);//发送接收到的字符数据
		HAL_UART_Transmit(&huart1, (uint8_t *)tx_dataend, strlen((char *)tx_dataend), 100);//发送字符串结束语
		//重新定义闹钟时间
		alarm_hours = (rx_data[0] - '0') * 10 +(rx_data[1] - '0');
		alarm_minutes = (rx_data[2] - '0') * 10 +(rx_data[3] - '0');
		alarm_seconds = (rx_data[4] - '0') * 10 +(rx_data[5] - '0');
	  HAL_UART_Transmit(&huart1, (uint8_t *)tx_data, strlen((char *)tx_data), 100);//发送字符串
		HAL_UART_Receive_IT(&huart1, rx_data, 6);//设置接收字符
    alarm_set = true;
}
/* GPIO的中断回调函数 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
		// GPIO_14启动计时
		if(GPIO_Pin == GPIO_PIN_14){
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7,0); //亮白灯
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,1); //灭黄灯
				is_timer_running = true; // 启动计时
				alarm_set = true;
		}
		//GPIO_15清零计时并停止
		if(GPIO_Pin == GPIO_PIN_15){
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7,1); //亮白灯
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,0); //灭黄灯
				seconds = 0; // 
				minutes = 0; // 
				hours = 0;   // 
				is_timer_running = false; //计时清零
				alarm_set = true;
		}
		//减速按键
		if(GPIO_Pin == GPIO_PIN_2){
//				htim1.Init.Period *= 10;
			  __HAL_TIM_SET_AUTORELOAD(&htim1, htim1.Instance->ARR * 10); // ????
//				HAL_TIM_Base_Stop_IT(&htim1); //stop TIM1
//				HAL_TIM_Base_Init(&htim1);    // initialize TIM1
//				HAL_TIM_Base_Start_IT(&htim1);  // TIM1
		}
		//加速按键
		if(GPIO_Pin == GPIO_PIN_3){
			  __HAL_TIM_SET_AUTORELOAD(&htim1, htim1.Instance->ARR / 10); // ????	
//			  htim1.Init.Period /= 10;
//				HAL_TIM_Base_Stop_IT(&htim1); //stop TIM1
//			  HAL_TIM_Base_Init(&htim1);    // initialize TIM1
//				HAL_TIM_Base_Start_IT(&htim1);  // TIM1
		}
		//GPIO_4选择时分秒
		if(GPIO_Pin == GPIO_PIN_4){
				selected_unit = (selected_unit + 1) % 3;
		}
		//GPIO_5——+1
		else if(GPIO_Pin == GPIO_PIN_5){
			  // 调节秒\分\时
				if (selected_unit == 0) { 
						seconds = (seconds + 1) % 60;
				}else if (selected_unit == 1){
						minutes = (minutes + 1) % 60;
				}else if (selected_unit == 2){
						hours = (hours + 1) % 24;
				}
		}
		//GPIO_6——-1
		else if(GPIO_Pin == GPIO_PIN_6){
				// 调节秒\分\时
				if (selected_unit == 0) { 
					seconds = (seconds == 0) ? 59 : seconds - 1;
				}else if (selected_unit == 1){
						minutes = (minutes == 0) ? 59 : minutes - 1;
				}else if (selected_unit == 2){
						hours = (hours == 0) ? 23 : hours - 1;
				}
		}
}



// 检查是否有闹铃
void Check_Alarm(void) 
{
    if (alarm_set && (hours == alarm_hours) && (minutes == alarm_minutes) && (seconds == alarm_seconds)) {
				// LED
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7,0); //亮灯白
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,1); //灭灯黄		
				// 启动蜂鸣器
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET); // 假设蜂鸣器连接到PA1，打开蜂鸣器
			  is_timer_running = true; //
    }
		if (alarm_set && (hours == alarm_hours) && (minutes == alarm_minutes) && (seconds == alarm_seconds + 5)) {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET); // 关闭蜂鸣器
        // 重新设置闹铃标识符避免重复触发
        alarm_set = false;
			  is_timer_running = true; //
    }
		if (is_timer_running == true ){
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7,0); //亮灯白
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,1); //灭灯黄
		}
		if (is_timer_running == false ){
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7,1); //亮灯白
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,0); //灭灯黄
		}
}



// 延迟函数
void delay(uint32_t x)
{
    uint32_t i, j;
    for (i = 0; i < x; i++)
    {
        for (j = 0; j < 100; j++)
        {
            __NOP(); // No operation
        }
    }
}

// 更新显示的时间值   
void display_time(void)
{
		// 清除之前显示
				GPIOB->ODR &= 0xFF00;       // 清除段位
				GPIOB->ODR |= seg[seconds % 10];  // 设置段码
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET); // Activate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET); // Deactivate current digit
        delay(20); // Short delay for visual persistence
				GPIOB->ODR |= 0xff;
		
				// 清除之前显示
				GPIOB->ODR &= 0xFF00;       // 清除段位
				GPIOB->ODR |= seg[seconds / 10];  // 设置段码
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET); // Activate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET); // Deactivate current digit
        delay(20); // Short delay for visual persistence
				GPIOB->ODR |= 0xff;
		
				// 清除之前显示
				GPIOB->ODR &= 0xFF00;       // 清除段位
				GPIOB->ODR |= seg[minutes % 10];  // 设置段码
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET); // Activate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET); // Deactivate current digit
        delay(20); // Short delay for visual persistence
				GPIOB->ODR |= 0xff;
		
				// 清除之前显示
				GPIOB->ODR &= 0xFF00;       // 清除段位
				GPIOB->ODR |= seg[minutes / 10];  // 设置段码
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET); // Activate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_SET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET); // Deactivate current digit
        delay(20); // Short delay for visual persistence
				GPIOB->ODR |= 0xff;
		
				// 清除之前显示
				GPIOB->ODR &= 0xFF00;       // 清除段位
				GPIOB->ODR |= seg[hours % 10];  // 设置段码
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET); // Activate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET); // Deactivate current digit
        delay(20); // Short delay for visual persistence
				GPIOB->ODR |= 0xff;
		
				// 清除之前显示
				GPIOB->ODR &= 0xFF00;       // 清除段位
				GPIOB->ODR |= seg[hours / 10];  // 设置段码
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET); // Activate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET); // Deactivate current digit
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET); // Deactivate current digit
        delay(20); // Short delay for visual persistence
        GPIOB->ODR |= 0xff;

//    uint8_t digits[6]; // 2 digits for hours, 2 for minutes, 2 for seconds

//    // Convert time to digits
//    digits[5] = hours / 10; // Tens of hours
//    digits[4] = hours % 10; // Units of hours
//    digits[3] = minutes / 10; // Tens of minutes
//    digits[2] = minutes % 10; // Units of minutes
//    digits[1] = seconds / 10; // Tens of seconds
//    digits[0] = seconds % 10; // Units of seconds

//    // Display each digit
//    for (int i = 0; i < 6; i++)
//    {
//        // 清除之前显示
//				GPIOB->ODR &= 0xFF00;       // 清除段位
//				GPIOB->ODR |= seg[digits[i]];  // 设置段码

//        for (int j = 0; j < 6; j++){
//						if (j == i) {  
//								HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8 + j, GPIO_PIN_SET); // Activate  
//						} else {  
//								HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8 + j, GPIO_PIN_RESET); // Deactivate  
//						}  
//				}
//        delay(2000); // Short delay for visual persistence
//				GPIOB->ODR |= 0xff;
//    }
}

/* TIM1中断回调函数，每秒触发一次 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if ( is_timer_running && htim == &htim1) {  // 如果TIM1触发中断
        // TIM1：每秒触发一次，增加时间计数
				seconds++;
        if (seconds >= 59) {
            seconds = 0;
            minutes++;
            if (minutes >= 59) {
                minutes = 0;
                hours++;
                if (hours >= 23) {
                    hours = 0;  // 达到23:59:59时清零
                    is_timer_running = false;
								}
            }
        }
				//检查闹铃
				Check_Alarm();
    } 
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

#ifdef  USE_FULL_ASSERT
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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
