/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.h
 * @brief          : Header for main.c file.
 *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

  /* Private includes ----------------------------------------------------------*/
  /* USER CODE BEGIN Includes */

  /* USER CODE END Includes */

  /* Exported types ------------------------------------------------------------*/
  /* USER CODE BEGIN ET */

  /* USER CODE END ET */

  /* Exported constants --------------------------------------------------------*/
  /* USER CODE BEGIN EC */

  /* USER CODE END EC */

  /* Exported macro ------------------------------------------------------------*/
  /* USER CODE BEGIN EM */

  /* USER CODE END EM */

  /* Exported functions prototypes ---------------------------------------------*/
  void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define DETECT_DOWN_Pin GPIO_PIN_13
#define DETECT_DOWN_GPIO_Port GPIOC
#define DETECT_UP_Pin GPIO_PIN_14
#define DETECT_UP_GPIO_Port GPIOC
#define GAIN1_Pin GPIO_PIN_0
#define GAIN1_GPIO_Port GPIOA
#define GAIN2_Pin GPIO_PIN_1
#define GAIN2_GPIO_Port GPIOA
#define GAIN3_Pin GPIO_PIN_2
#define GAIN3_GPIO_Port GPIOA
#define GAIN4_Pin GPIO_PIN_3
#define GAIN4_GPIO_Port GPIOA
#define GAIN5_Pin GPIO_PIN_4
#define GAIN5_GPIO_Port GPIOA
#define GAIN6_Pin GPIO_PIN_5
#define GAIN6_GPIO_Port GPIOA
#define GAIN7_Pin GPIO_PIN_6
#define GAIN7_GPIO_Port GPIOA
#define GAIN8_Pin GPIO_PIN_7
#define GAIN8_GPIO_Port GPIOA
#define GAIN9_Pin GPIO_PIN_0
#define GAIN9_GPIO_Port GPIOB
#define ALL_EMR_STOP_Pin GPIO_PIN_12
#define ALL_EMR_STOP_GPIO_Port GPIOB
#define SER_Pin GPIO_PIN_13
#define SER_GPIO_Port GPIOB
#define RCK_Pin GPIO_PIN_14
#define RCK_GPIO_Port GPIOB
#define SCK_Pin GPIO_PIN_15
#define SCK_GPIO_Port GPIOB
#define BUZZER_Pin GPIO_PIN_12
#define BUZZER_GPIO_Port GPIOA
#define BLDC_STOP_Pin GPIO_PIN_15
#define BLDC_STOP_GPIO_Port GPIOA
#define BLDC_CW_CCW_Pin GPIO_PIN_3
#define BLDC_CW_CCW_GPIO_Port GPIOB
#define SLOPE_BREAK_Pin GPIO_PIN_5
#define SLOPE_BREAK_GPIO_Port GPIOB
#define SLOPE_FWD_REV_Pin GPIO_PIN_6
#define SLOPE_FWD_REV_GPIO_Port GPIOB
#define BLDC_SENSOR_Pin GPIO_PIN_7
#define BLDC_SENSOR_GPIO_Port GPIOB

  /* USER CODE BEGIN Private defines */

#define RUN_MODE 0x01
#define STOP_MODE 0x31
#define PAUSE_MODE 0x32
#define EMERGENCY_MODE 0x40

  // SLOPE Motor Control

#define SLOPE_FORWARD() HAL_GPIO_WritePin(SLOPE_FWD_REV_GPIO_Port, SLOPE_FWD_REV_Pin, GPIO_PIN_RESET);
#define SLOPE_REVERSE() HAL_GPIO_WritePin(SLOPE_FWD_REV_GPIO_Port, SLOPE_FWD_REV_Pin, GPIO_PIN_SET);

#define SLOPE_BRAKE_ON() HAL_GPIO_WritePin(SLOPE_BREAK_GPIO_Port, SLOPE_BREAK_Pin, GPIO_PIN_SET);
#define SLOPE_BRAKE_OFF() HAL_GPIO_WritePin(SLOPE_BREAK_GPIO_Port, SLOPE_BREAK_Pin, GPIO_PIN_RESET);

// BLDC Motor Control
#define BLDC_MOTOR_START() HAL_GPIO_WritePin(BLDC_STOP_GPIO_Port, BLDC_STOP_Pin, GPIO_PIN_SET);
#define BLDC_MOTOR_STOP() HAL_GPIO_WritePin(BLDC_STOP_GPIO_Port, BLDC_STOP_Pin, GPIO_PIN_RESET);

#define BLDC_SET_DIR(dir) HAL_GPIO_WritePin(BLDC_CW_CCW_GPIO_Port, BLDC_CW_CCW_Pin, (dir));

// DEFINE BLDC_SENSOR_READ() HAL_GPIO_ReadPin(BLDC_SENSOR_GPIO_Port, BLDC_SENSOR_Pin)
#define BLDC_SENSOR_READ() ((HAL_GPIO_ReadPin(BLDC_SENSOR_GPIO_Port, BLDC_SENSOR_Pin) == GPIO_PIN_RESET) ? 0 : 1)

#define BLDC_SENSOR_ACTIVE() (HAL_GPIO_ReadPin(BLDC_SENSOR_GPIO_Port, BLDC_SENSOR_Pin) == GPIO_PIN_RESET)

#define DETECT_REVERSE_ACTIVE() (HAL_GPIO_ReadPin(DETECT_DOWN_GPIO_Port, DETECT_DOWN_Pin) == GPIO_PIN_RESET)

#define DETECT_FORWARD_ACTIVE() (HAL_GPIO_ReadPin(DETECT_UP_GPIO_Port, DETECT_UP_Pin) == GPIO_PIN_RESET)

  extern uint8_t MODE_SELECT;
  extern _Bool cw_ccw; // 0: CW, 1: CCW

  /* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
