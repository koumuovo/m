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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bsp_modules.h"
#include "debug_page.h"
#include "speed_control.h"
#include "vofa.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* 灰度硬件采样留在前台慢任务。 */
#define GRAY_TASK_PERIOD_MS        5U
/* 基础循迹已启用。 */
#define TRACK_CONTROL_ENABLE       1U
/* 循迹 PD 参数由 VOFA+ 在线调参 (g_vofa_tune)，默认值见 vofa.c。 */
#define TRACK_KP_DEN               1
#define TRACK_KD_DEN               1
/* 板载 KEY0 中断防抖时间，单位 ms。 */
#define MOTOR_KEY_DEBOUNCE_MS      100U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static uint32_t g_debug_tick_ms;
static uint32_t g_gray_tick_ms;
static uint32_t g_imu_tick_ms;
static int16_t g_track_error;
static int16_t g_track_last_error;
static volatile uint8_t g_motor_key_toggle_request;
static volatile uint32_t g_motor_key_last_irq_tick_ms;
/* USER CODE BEGIN PV */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void Background_TaskDispatch(void);
static void Control_Task_10ms(void);
static void Track_Task_10ms(void);
static void Imu_Task_10ms(void);
static void Debug_Task_100ms(void);
static void MotorEnable_KeyTask(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void Background_TaskDispatch(void)
{
  uint32_t now_tick_ms;

  now_tick_ms = HAL_GetTick();

  if ((now_tick_ms - g_gray_tick_ms) >= GRAY_TASK_PERIOD_MS)
  {
    g_gray_tick_ms = now_tick_ms;
    GraySensor_Update();
  }

  if ((now_tick_ms - g_imu_tick_ms) >= 10U)
  {
    g_imu_tick_ms = now_tick_ms;
    Imu_Task_10ms();
  }

  MotorEnable_KeyTask();

  if ((now_tick_ms - g_debug_tick_ms) >= 100U)
  {
    g_debug_tick_ms = now_tick_ms;
    Debug_Task_100ms();
  }
}

static void Control_Task_10ms(void)
{
  Encoder_Update_10ms();
  SpeedControl_Update_10ms();
}

static void Track_Task_10ms(void)
{
  uint8_t gray_bits;
  int16_t weighted_sum;
  int16_t active_count;
  int16_t center_error;
  int16_t delta_error;
  int16_t turn_out;
  int16_t left_target;
  int16_t right_target;

  gray_bits = GraySensor_GetLatestInverted();

#if (TRACK_CONTROL_ENABLE != 0U)
  weighted_sum = 0;
  active_count = 0;

  if ((gray_bits & 0x01U) != 0U) { weighted_sum -= 7; active_count++; }
  if ((gray_bits & 0x02U) != 0U) { weighted_sum -= 5; active_count++; }
  if ((gray_bits & 0x04U) != 0U) { weighted_sum -= 3; active_count++; }
  if ((gray_bits & 0x08U) != 0U) { weighted_sum -= 1; active_count++; }
  if ((gray_bits & 0x10U) != 0U) { weighted_sum += 1; active_count++; }
  if ((gray_bits & 0x20U) != 0U) { weighted_sum += 3; active_count++; }
  if ((gray_bits & 0x40U) != 0U) { weighted_sum += 5; active_count++; }
  if ((gray_bits & 0x80U) != 0U) { weighted_sum += 7; active_count++; }

  if (active_count == 0)
  {
    SpeedControl_SetTarget(g_vofa_tune.track_base_speed, g_vofa_tune.track_base_speed);
    return;
  }

  center_error = (int16_t)(weighted_sum / active_count);
  delta_error = (int16_t)(center_error - g_track_last_error);
  turn_out = (int16_t)(((center_error * g_vofa_tune.track_kp_num) / TRACK_KP_DEN)
                     + ((delta_error * g_vofa_tune.track_kd_num) / TRACK_KD_DEN));

  if (turn_out > g_vofa_tune.track_turn_limit)
  {
    turn_out = g_vofa_tune.track_turn_limit;
  }
  else if (turn_out < (int16_t)(-g_vofa_tune.track_turn_limit))
  {
    turn_out = (int16_t)(-g_vofa_tune.track_turn_limit);
  }

  left_target = (int16_t)(g_vofa_tune.track_base_speed + turn_out);
  right_target = (int16_t)(g_vofa_tune.track_base_speed - turn_out);
  SpeedControl_SetTarget(left_target, right_target);
  g_track_error = center_error;
  g_track_last_error = center_error;
#endif
}

static void Imu_Task_10ms(void)
{
  MPU6050_Update_10ms();
}

static void Debug_Task_100ms(void)
{
  SpeedControl_StatusTypeDef sc_status;

  DebugPage_SetYaw(MPU6050_GetYawDeg());
  DebugPage_Update_100ms();

  sc_status = SpeedControl_GetStatus();
  {
    float vofa_data[4];
    vofa_data[0] = (float)sc_status.left_target_counts;
    vofa_data[1] = (float)sc_status.left_measured_counts;
    vofa_data[2] = (float)sc_status.right_target_counts;
    vofa_data[3] = (float)sc_status.right_measured_counts;
    NVIC_DisableIRQ(USART2_IRQn);
    Vofa_SendFloats(vofa_data, 4, 10);
    NVIC_EnableIRQ(USART2_IRQn);
  }
  Vofa_ProcessCommands();
}

static void MotorEnable_KeyTask(void)
{
  uint8_t key_state;

  key_state = (uint8_t)HAL_GPIO_ReadPin(KEY0_PE4_GPIO_Port, KEY0_PE4_Pin);
  DebugPage_SetMotorKeyState(key_state, Motor_IsEnabled());

  if (g_motor_key_toggle_request != 0U)
  {
    g_motor_key_toggle_request = 0U;
    if (Motor_IsEnabled() == 0U)
    {
      Motor_Enable();
    }
    else
    {
      Motor_Disable();
    }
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
  MX_TIM2_Init();
  MX_TIM4_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_TIM3_Init();
  MX_TIM6_Init();
  /* USER CODE BEGIN 2 */
  /* 启动自检：发送可读 ASCII 验证串口链路 */
  {
    static const char boot_msg[] = "\r\n=== USART2 OK ===\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)boot_msg, (uint16_t)(sizeof(boot_msg) - 1U), 200U);
  }
  BSP_Modules_Init();
  Vofa_Init();
  DebugPage_Init();
  g_debug_tick_ms = HAL_GetTick();
  g_gray_tick_ms = HAL_GetTick();
  g_imu_tick_ms = HAL_GetTick();
  g_track_error = 0;
  g_track_last_error = 0;
  g_motor_key_toggle_request = 0U;
  g_motor_key_last_irq_tick_ms = 0U;
  GraySensor_Update();
  HAL_TIM_Base_Start_IT(&htim6);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    Background_TaskDispatch();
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
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    Vofa_RxCpltCallback();
  }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM6)
  {
    Control_Task_10ms();
    Track_Task_10ms();
  }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  uint32_t now_tick_ms;

  if (GPIO_Pin == KEY0_PE4_Pin)
  {
    now_tick_ms = HAL_GetTick();
    if ((now_tick_ms - g_motor_key_last_irq_tick_ms) >= MOTOR_KEY_DEBOUNCE_MS)
    {
      g_motor_key_last_irq_tick_ms = now_tick_ms;
      g_motor_key_toggle_request = 1U;
    }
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
