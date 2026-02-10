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
#include <stdio.h>
#include "uart.h"
#include "display.h"
#include "BLDC_moter.h"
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
TIM_HandleTypeDef htim1;

/* USER CODE BEGIN PV */

/* Software timer state (derived from TIM1 base interrupt = 1 ms tick) */
volatile uint32_t ms_tick = 0;

/* Internal counters used by ISR */
volatile uint16_t _cnt_10ms = 0;
volatile uint16_t _cnt_100ms = 0;
volatile uint16_t _cnt_500ms = 0;
volatile uint16_t _cnt_1000ms = 0;
volatile uint16_t Warming_timerout = 0;
volatile uint16_t bldcStartTimeout = 0;   // BLDC SW 시작 딜레이 타임
volatile uint16_t bldc_1time_Timeout = 0; // BLDC 1회전 딜레이 타임

uint8_t current_digit = 0;

_Bool cw_ccw = 0; // 0: CW, 1: CCW

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */

void Buzzer_On(void);
void Buzzer_Off(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

uint32_t start_tick = 0;
uint32_t current_tick;
uint32_t tick = 0;
uint8_t MODE_SELECT = STOP_MODE;

uint8_t btn_vol_prev = 1;
uint8_t prev_mode = RUN_MODE;

uint8_t buzzer_on = 0;
uint32_t buzzer_timer = 0;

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
  // printf("UART printf test!\r\n");
  /* Start TIM1 base in interrupt mode */

  HAL_UART_Receive_IT(&huart1, &uart_rx, 1);

  if (HAL_TIM_Base_Start_IT(&htim1) != HAL_OK)
  {
    /* Starting Error */
    Error_Handler();
  }

  start_tick = HAL_GetTick();
  MODE_SELECT = STOP_MODE;

  SLOPE_BRAKE_ON();     // 브레이크 On
  cw_ccw = 0;           // 기본 방향 CW 설정
  BLDC_SET_DIR(cw_ccw); // BLDC 모터 CW 방향 설정  cw = 0 ccw = 1
  BLDC_MOTOR_STOP();    // BLDC 모터 동작 시작

  // MOTOR_SLOPE_STOP();

  Gain_All_Off();

  BLDC_StartHoming();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    uint8_t bldc_sw = BLDC_SENSOR_READ();

    current_tick = HAL_GetTick();
    if (current_tick - start_tick >= 1000)
    {
      tick++; // count seconds
      start_tick = current_tick;
    }

    if (packet_ready)
    {
      packet_ready = 0;
      UART_Parse(uart_buf);
    }

    if (MODE_SELECT == RUN_MODE)
    {
      prev_mode = MODE_SELECT;

      if (bldc_sw != btn_vol_prev)
      {
        btn_vol_prev = bldc_sw;
        if (bldc_sw == 1) // 버튼 눌림
        {
          if (bldcStartTimeout == 0)
          {
            BlbcLotationCnt--;
            if (BlbcLotationCnt == 0)
            {
              cw_ccw = !cw_ccw;                // 방향 전환
              BlbcLotationCnt = BLDC_LOCATION; // 위치 초기화
              BLDC_MOTOR_STOP()
              bldc_1time_Timeout = 100; // 1초  정지 대기
            }
            bldcStartTimeout = 150;                      // 1.5초 디바운스 타임
            uint8_t data[2] = {cw_ccw, BlbcLotationCnt}; // cw_ccw, BlbcLotationCnt
            UART_SendPacket(0x33, data, 2);
          }
        }
        btn_vol_prev = bldc_sw;
      }

      bldc_stop_running = 0;  // 감속 정지 시퀀스 중단
      bldc_speed_running = 1; // 일반 속도 제어 시작

      slope_homing_done = 0;
      bldc_homing_done = 0;

      BLDC_SET_DIR(cw_ccw); // BLDC 모터 CCW 방향 설정
      BLDC_MOTOR_START();   // BLDC 모터 동작 시작
    }
    else if (MODE_SELECT == STOP_MODE)
    {
      if (STOP_MODE != prev_mode)
      {

        // 다른 모드로 바뀌면 현재 모드 기록 변경

        /* ---------- BLDC ---------- */
        cw_ccw = 0; // 기본 방향 CW 설정
        // BLDC_MOTOR_STOP();    // BLDC 모터 동작 정지
        BLDC_SET_DIR(cw_ccw);   // BLDC 모터 CW 방향 설정
        stop_timeout = 0;       // STOP 감속 타이머 초기화
        bldc_stop_running = 1;  // 감속 정지 시퀀스 시작
        bldc_speed_running = 0; // 일반 속도 제어 중단
        BLDC_SetSpeedTarget(1); // 최소 속도(1단)로 설정

        /* ---------- SLOPE ---------- */
        slope_homing = 1;
        slope_homing_done = 0;

        // ✅ 부저 5초 시작
        buzzer_on = 1;
        buzzer_timer = 5000; // 5초 (ms 단위)
        Buzzer_On();

        Warming_timerout = 0;

        // DOWN 리미트가 아직 안 눌렸으면 이동
        if (!DETECT_REVERSE_ACTIVE())
        {
          // if (slope_current > 1)
          {
            MOTOR_SLOPE_DOWN();
          }
        }

        prev_mode = STOP_MODE;
      }

      if (bldc_speed_current == 1)
      {
        if (BLDC_SENSOR_ACTIVE())
        {
          Gain_All_Off();
          BLDC_MOTOR_STOP();
          bldc_homing = 0;
          bldc_homing_done = 1;
          homing_timeout_sec = 0;
          bldc_speed_current = 1; // 초기 속도 1단 설정
        }
      }

      if (DETECT_REVERSE_ACTIVE())
      {
        MOTOR_SLOPE_STOP();
        slope_current = 1; // 최소단 기준
        slope_target = 1;
        slope_homing = 0;
        slope_homing_done = 1;
      }

      if (Warming_timerout > 500)
      {
        Warming_timerout = 0;

        if (bldc_homing_done == 0 || slope_homing_done == 0)
        {
          uint8_t data0[1] = {
              cw_ccw,
          }; // cw_ccw, BlbcLotationCnt
          UART_SendPacket(0xA0, data0, 1);
        }
      }
    }
    else if (MODE_SELECT == PAUSE_MODE)
    {
      BLDC_MOTOR_STOP(); // BLDC 모터 동작 정지
      SLOPE_BRAKE_ON();  // 브레이크 On
    }
    else if (MODE_SELECT == EMERGENCY_MODE)
    {
      BLDC_MOTOR_STOP(); // BLDC 모터 동작 정지
      SLOPE_BRAKE_ON();  // 브레이크 On
    }

    if (MODE_SELECT != RUN_MODE)
    {
      DisplayFND_All(tiemr_count, 1);
    }
    else
    {
      if (tiemr_count[3] % 2 == 0)
      {
        DisplayFND_All(tiemr_count, 1);
      }
      else
      {
        DisplayFND_All(tiemr_count, 0);
      }
    }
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
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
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
 * @brief TIM1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 71;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */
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
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GAIN1_Pin | GAIN2_Pin | GAIN3_Pin | GAIN4_Pin | GAIN5_Pin | GAIN6_Pin | GAIN7_Pin | GAIN8_Pin | BUZZER_Pin | BLDC_STOP_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GAIN9_Pin | SER_Pin | RCK_Pin | SCK_Pin | BLDC_CW_CCW_Pin | SLOPE_BREAK_Pin | SLOPE_FWD_REV_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : DETECT_DOWN_Pin DETECT_UP_Pin */
  GPIO_InitStruct.Pin = DETECT_DOWN_Pin | DETECT_UP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : GAIN1_Pin GAIN2_Pin GAIN3_Pin GAIN4_Pin
                           GAIN5_Pin GAIN6_Pin GAIN7_Pin GAIN8_Pin
                           BUZZER_Pin BLDC_STOP_Pin */
  GPIO_InitStruct.Pin = GAIN1_Pin | GAIN2_Pin | GAIN3_Pin | GAIN4_Pin | GAIN5_Pin | GAIN6_Pin | GAIN7_Pin | GAIN8_Pin | BUZZER_Pin | BLDC_STOP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : GAIN9_Pin SER_Pin RCK_Pin SCK_Pin
                           BLDC_CW_CCW_Pin SLOPE_BREAK_Pin SLOPE_FWD_REV_Pin */
  GPIO_InitStruct.Pin = GAIN9_Pin | SER_Pin | RCK_Pin | SCK_Pin | BLDC_CW_CCW_Pin | SLOPE_BREAK_Pin | SLOPE_FWD_REV_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : ALL_EMR_STOP_Pin BLDC_SENSOR_Pin */
  GPIO_InitStruct.Pin = ALL_EMR_STOP_Pin | BLDC_SENSOR_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
uint8_t EMR_Read(void)
{
  return HAL_GPIO_ReadPin(ALL_EMR_STOP_GPIO_Port, ALL_EMR_STOP_Pin);
}

void ALL_EMR_STOP(void)
{

  // BLDC STOP 신호
  BLDC_MOTOR_STOP();

  // SLOPE 모터 정지
  SLOPE_BRAKE_ON();

  // 내부 동작 변수 초기화
  // timer_remaining = 0;
  // speed_value = 0;
  // slope_value = 0;
  SendEMRStatus();
  // printf("!!! EMERGENCY STOP ACTIVATED !!!\n");
}

/**
 * @brief  Period elapsed callback in non blocking mode
 * @note   This function is called from HAL_TIM_IRQHandler when a period elapses
 * @param  htim TIM handle
 * @retval None
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM1)
  {
    /* base 1ms tick */
    ms_tick++;

    current_digit++;
    Warming_timerout++;

    if (buzzer_on)
    {
      if (buzzer_timer > 0)
      {
        buzzer_timer--;
        if (buzzer_timer == 0)
        {
          buzzer_on = 0;
          Buzzer_Off();
        }
      }
    }

    if (current_digit >= 4)
      current_digit = 0;

    /* increment internal counters */
    _cnt_10ms++;

    /* set flags when thresholds reached (ISR context) */
    if (_cnt_10ms >= 10)
    {
      Slope_Task_1s();
      _cnt_10ms = 0;
      _cnt_100ms++;

      if (bldc_1time_Timeout > 0)
      {
        bldc_1time_Timeout--;
        if (bldc_1time_Timeout == 0)
        {
          if (MODE_SELECT == RUN_MODE)
            BLDC_MOTOR_START();
        }
      }

      if (bldcStartTimeout > 0)
      {
        bldcStartTimeout--;
      }
    }

    if (_cnt_100ms >= 10)
    {
      _cnt_100ms = 0;
      _cnt_500ms++;
    }

    if (_cnt_500ms >= 5)
    {
      _cnt_500ms = 0;
      _cnt_1000ms++;
      if (EMR_Read() == GPIO_PIN_SET) // 눌렸을 때
      {
        MODE_SELECT = EMERGENCY_MODE;
        ALL_EMR_STOP();
      }
    }

    if (_cnt_1000ms >= 2)
    {
      // HAL_GPIO_TogglePin(SLOPE_FWD_REV_GPIO_Port, SLOPE_FWD_REV_Pin);
      _cnt_1000ms = 0;

      BLDC_Speed_Task_1s();
      BLDC_Stop_Task_1s();
      BLDC_Homing_Task_1s();
    }
  }
}

void Buzzer_On(void)
{
  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);
}

void Buzzer_Off(void)
{
  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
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
