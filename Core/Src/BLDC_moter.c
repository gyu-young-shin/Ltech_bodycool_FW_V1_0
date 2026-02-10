/*
 * BLDC_moter.c
 *
 *  Created on: Jan 7, 2026
 *      Author: MC
 */

#include "BLDC_moter.h"

uint8_t speead_level = 0; // 기본 GAIN 레벨
/* Slope control */
uint8_t slope_target = 1;  // 목표 단계
uint8_t slope_current = 1; // 현재 단계
uint16_t slope_timer_sec = 0;
uint8_t slope_running = 0; // 동작 중 여부 (1=Up/Down 진행 중)

uint8_t slope_homing = 0;
uint8_t slope_homing_done = 0;

uint8_t bldc_speed_current = 1; // 현재 적용된 속도 (GAIN)
uint8_t bldc_speed_target = 1;  // UART로 받은 목표 속도
uint8_t bldc_speed_running = 0; // 단계 이동 중 여부

uint8_t bldc_stop_running = 0; // STOP 감속 중 플래그

uint8_t stop_timeout = 0; // STOP 감속 중 플래그

uint8_t bldc_homing = 0;      // 호밍 동작 중 플래그
uint8_t bldc_homing_done = 0; // 호밍 완료 플래그

uint16_t homing_timeout_sec = 0; // 호밍 타임아웃 카운터

#define STEP_TIME_SEC 450 // 단계당 3초

void BLDC_SetSpeedTarget(uint8_t level)
{
    if (level < 1)
        level = 1;
    if (level > 9)
        level = 9;

    bldc_speed_target = level;

    if (bldc_speed_target != bldc_speed_current)
    {
        bldc_speed_running = 1; // 단계 이동 시작
    }
}

void BLDC_Speed_Task_1s(void)
{
    if (!bldc_speed_running)
        return;

    if (bldc_speed_target > bldc_speed_current)
    {
        bldc_speed_current++;
        Gain_Set(bldc_speed_current);
    }
    else if (bldc_speed_target < bldc_speed_current)
    {
        bldc_speed_current--;
        Gain_Set(bldc_speed_current);
    }

    // 목표 도달
    if (bldc_speed_current == bldc_speed_target)
    {
        bldc_speed_running = 0;
        // UART_SendSpeed(bldc_speed_current);  // 선택
    }
}

void BLDC_Stop_Task_1s(void)
{

    if (!bldc_stop_running)
        return;

    stop_timeout++;

    if (stop_timeout > 20) // 10초 이상 센서 미감지
    {
        BLDC_MOTOR_STOP();
        Gain_All_Off();
        bldc_stop_running = 0;
        stop_timeout = 0;
    }

    // ▶ 센서 감지되면 즉시 정지
    if (BLDC_SENSOR_ACTIVE())
    {
        BLDC_MOTOR_STOP();
        Gain_All_Off();

        bldc_speed_current = 0;
        bldc_stop_running = 0;
        stop_timeout = 0;

        return;
    }

    // ▶ 센서 아직 미감지 → 감속
    if (bldc_speed_current > 1)
    {
        bldc_speed_current--;
        Gain_Set(bldc_speed_current);
    }
    else
    {
        // 최소 속도(1단) 유지하며 센서 대기
        Gain_Set(1);
    }
}

void BLDC_StartHoming(void)
{
    bldc_homing = 1;
    bldc_homing_done = 0;

    BLDC_SET_DIR(CW);   // 기준 방향
    Gain_Set(1);        // 아주 낮은 속도
    BLDC_MOTOR_START(); // 모터 구동
}

void BLDC_Homing_Task_1s(void)
{
    if (!bldc_homing)
        return;

    homing_timeout_sec++;

    if (homing_timeout_sec > 20) // 10초 제한
    {
        Gain_All_Off();
        BLDC_MOTOR_STOP();
        bldc_homing = 0;
        homing_timeout_sec = 0;
        bldc_homing_done = 1;

        // ERROR 처리
        // UART_SendError(HOMING_FAIL);
    }
}

void Gain_Set(uint8_t level)
{
    // 1~9 외 값이면 무시
    if (level < 1 || level > 9)
        return;
    speead_level = level;

    // 해당 GAIN만 ON
    switch (level)
    {
    case 1:
        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
        break;
    case 2:
        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
        break;
    case 3:
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_SET);

        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
        break;
    case 4:
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_SET);

        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
        break;
    case 5:
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_SET);

        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
        break;
    case 6:
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_SET);

        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
        break;
    case 7:
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
        break;
    case 8:
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_SET);

        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
        break;
    case 9:
        HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
        break;
    }
}

void Gain_All_Off(void)
{
    HAL_GPIO_WritePin(GAIN1_GPIO_Port, GAIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GAIN2_GPIO_Port, GAIN2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAIN3_GPIO_Port, GAIN3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAIN4_GPIO_Port, GAIN4_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAIN5_GPIO_Port, GAIN5_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAIN6_GPIO_Port, GAIN6_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAIN7_GPIO_Port, GAIN7_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAIN8_GPIO_Port, GAIN8_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAIN9_GPIO_Port, GAIN9_Pin, GPIO_PIN_RESET);
}

void Slope_Task_1s()
{

    if (!slope_running)
        return; // 동작 중이 아닐 때 skip

    slope_timer_sec++;

    if (slope_timer_sec >= STEP_TIME_SEC)   //4200ms 경과 4.2초
    {
        slope_timer_sec = 0;

        if (slope_target > slope_current)
            slope_current++;
        else if (slope_target < slope_current)
            slope_current--;

        // 목표단 도달?
        if (slope_current == slope_target)
        {
            slope_running = 0;
            MOTOR_SLOPE_STOP(); // 릴레이 Off
            // UART_SendSlopePosition(slope_current);  // Python에 보고
        }
    }
}
uint8_t slope_direct = 0; // 0:정지, 1:상승, 2:하강

void Slope_SetTarget(uint8_t level)
{
    if (level < 1)
        level = 1;
    if (level > 6)
        level = 6;

    slope_target = level;

    if (slope_target > slope_current)
    {
        MOTOR_SLOPE_UP();
        slope_running = 1;
        slope_timer_sec = 0;
        slope_direct =2;
    }
    else if (slope_target < slope_current)
    {
        MOTOR_SLOPE_DOWN();
        slope_running = 1;
        slope_timer_sec = 0;
 		slope_direct =1;
    }
    else
    {
        slope_running = 0;
        MOTOR_SLOPE_STOP();
   	    slope_direct =0;
    }
}

void MOTOR_SLOPE_STOP(void)
{
    SLOPE_REVERSE();
    SLOPE_BRAKE_ON();
}

void MOTOR_SLOPE_UP(void)
{

    if (DETECT_FORWARD_ACTIVE())
    {
        MOTOR_SLOPE_STOP();
        slope_current = 6; // 최고단
        return;
    }

    SLOPE_FORWARD() // FWD
    SLOPE_BRAKE_OFF();
}

void MOTOR_SLOPE_DOWN(void)
{
    if (DETECT_REVERSE_ACTIVE())
    {
        MOTOR_SLOPE_STOP();
        slope_current = 1; // 최소단
        return;
    }

    SLOPE_REVERSE()
    SLOPE_BRAKE_OFF();
}
