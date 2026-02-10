/*
 * uart.c
 *
 *  Created on: Jan 5, 2026
 *      Author: user
 */
#include <stdio.h>
#include "uart.h"
#include "BLDC_moter.h"

/* UART 수신용 변수 */
uint8_t uart_rx;
uint8_t uart_buf[64];
uint8_t uart_idx = 0;

uint8_t BLDC_LOCATION = 0;
uint8_t BlbcLotationCnt = 0;

uint8_t packet_ready = 0;

uint8_t tiemr_count[4] = {
    0,
};

#define CMD_PING 0xA0 // Pi → STM32
#define CMD_ACK 0xA1  // STM32 → Pi

UART_HandleTypeDef huart1;

int _write(int file, char *ptr, int len)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)ptr, len, HAL_MAX_DELAY);
    return len;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        // ----- 패킷 시작(0xAA 발견) -----
        if (uart_rx == 0xAA)
            uart_idx = 0;

        // ----- 버퍼에 저장 -----
        uart_buf[uart_idx++] = uart_rx;

        // ----- 패킷 완성 시점 판단 -----
        if (uart_idx >= 4) // LEN 읽을 준비됨
        {
            uint8_t len = uart_buf[3];
            if (uart_idx >= (4 + len + 2)) // CRC 포함 길이 도달
            {
                packet_ready = 1;
                uart_idx = 0;
            }
        }

        // ----- 다음 바이트 수신 준비 -----
        HAL_UART_Receive_IT(&huart1, &uart_rx, 1);
    }
}

uint16_t Modbus_CRC16(uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < len; i++)
    {
        crc ^= buf[i];
        for (int j = 0; j < 8; j++)
        {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return crc;
}

// -----------------------------
//  UART Send Packet Function
// -----------------------------
void UART_SendPacket(uint8_t cmd, uint8_t *data, uint8_t len)
{
    uint8_t packet[64];
    uint16_t index = 0;

    // HEADER
    packet[index++] = 0xAA; // Start
    packet[index++] = 0x01; // Address
    packet[index++] = cmd;  // Command
    packet[index++] = len;  // Length

    // DATA
    for (uint8_t i = 0; i < len; i++)
        packet[index++] = data[i];

    // CRC
    uint16_t crc = Modbus_CRC16(packet, index);
    packet[index++] = crc & 0xFF;        // CRC_L
    packet[index++] = (crc >> 8) & 0xFF; // CRC_H

    HAL_UART_Transmit(&huart1, packet, index, 10);
}
void UART_Parse(uint8_t *p)
{
    uint8_t start = p[0];
    // uint8_t addr = p[1];
    uint8_t cmd = p[2];
    uint8_t len = p[3];

    uint8_t *data = &p[4];

    // CRC 확인
    uint16_t crc_r = p[4 + len] | (p[5 + len] << 8);
    uint16_t crc_c = Modbus_CRC16(p, 4 + len);

    if (start != 0xAA)
        return;
    if (crc_r != crc_c)
        return;

    switch (cmd)
    {

    case CMD_PING:
        // 🔥 가장 중요
        UART_SendPacket(CMD_ACK, NULL, 0);
        break;

    case 0x10:
        SetSpeed(data[0]);
        break;
    case 0x11:
        SetSlope(data[0]);
        break;
    case 0x12:
        SetLocation(data[0]);
        break;

    case 0x20:
    {
        uint16_t sec = data[0] | (data[1] << 8);
        SetTimer(sec);
    }
    break;

    case 0x30:
        StartMotor();
        SetSpeed(data[0]);
        SetLocation(data[1]);
        Slope_SetTarget(data[2]);

        break;
    case 0x31:
        StopMotor();
        break;
    case 0x32:
        PauseMotor();
        break;

    default:
        break;
    }
}
void SendEMRStatus(void)
{
    uint8_t data = 0x01; // 1 = EMR STOP
    UART_SendPacket(0x40, &data, 1);
}

void SetTimer(uint16_t sec)
{

  //  printf("Timer Set: %d sec\n", sec);

    // 즉시 FND에 표시
    DisplayTimeMMSS(sec);
}

void SetSpeed(uint8_t speed)
{
	if(MODE_SELECT == RUN_MODE){
    // 속도 핀 제어
    BLDC_SetSpeedTarget(speed);
	}
    // printf("Speed set to %d\n", speed);
}

void SetLocation(uint8_t location)
{
    BLDC_LOCATION = location;
    BlbcLotationCnt = location;
}

void SetSlope(uint8_t slope)
{
    if (MODE_SELECT == STOP_MODE)
        return;
    // 경사 제어
    Slope_SetTarget(slope);
    //printf("Slope set to %d\n", slope);
}

void StartMotor(void)
{
    MODE_SELECT = RUN_MODE;
}

void StopMotor(void)
{
    MODE_SELECT = STOP_MODE;
}
void PauseMotor(void)
{
    MODE_SELECT = PAUSE_MODE;
}
