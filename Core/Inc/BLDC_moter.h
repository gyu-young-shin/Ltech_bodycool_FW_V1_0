/*
 * BLDC_moter.h
 *
 *  Created on: Jan 7, 2026
 *      Author: MC
 */

#ifndef INC_BLDC_MOTER_H_
#define INC_BLDC_MOTER_H_

// #include "main.h"
#include "uart.h"

void Gain_Set(uint8_t level);
void Slope_SetTarget(uint8_t level);

void Slope_Task_1s();
void MOTOR_SLOPE_DOWN(void);
void MOTOR_SLOPE_UP(void);
void MOTOR_SLOPE_STOP(void);
void BLDC_Speed_Task_1s(void);
void BLDC_SetSpeedTarget(uint8_t level);
void Gain_All_Off(void);
void BLDC_Stop_Task_1s(void);
void BLDC_StartHoming(void);
void BLDC_Homing_Task_1s(void);

#define CW 0
#define CCW 1

extern uint8_t speead_level;  // 기본 GAIN 레벨
extern uint8_t slope_target;  // 목표 단계
extern uint8_t slope_current; // 현재 단계
extern uint8_t slope_running; // 동작 중 여부 (1=Up/Down 진행 중)

extern uint8_t bldc_speed_target;  // UART로 받은 목표 속도
extern uint8_t bldc_speed_running; // 단계 이동 중 여부
extern uint8_t bldc_speed_current; // 현재 적용된 속도 (GAIN)
extern uint8_t bldc_stop_running;  // STOP 감속 중 플래그
extern uint8_t stop_timeout;       // STOP 감속 중 플래그

extern uint8_t slope_homing;
extern uint8_t slope_homing_done;

extern uint8_t bldc_homing;      // 호밍 동작 중 플래그
extern uint8_t bldc_homing_done; // 호밍 완료 플래그

extern uint16_t homing_timeout_sec; // 호밍 타임아웃 카운터

#endif /* INC_BLDC_MOTER_H_ */
