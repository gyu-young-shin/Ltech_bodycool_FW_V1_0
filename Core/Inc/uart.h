/*
 * uart.h
 *
 *  Created on: Jan 5, 2026
 *      Author: user
 */

#ifndef INC_UART_H_
#define INC_UART_H_

#include "main.h "
#include "stm32f1xx_hal.h"
#include "display.h"

extern uint8_t uart_rx;
extern uint8_t uart_buf[64];
extern uint8_t uart_idx;

extern uint8_t packet_ready;
extern uint8_t tiemr_count[4];
extern UART_HandleTypeDef huart1;
extern uint8_t BLDC_LOCATION;
extern uint8_t BlbcLotationCnt;

int _write(int file, char *ptr, int len);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
void UART_Parse(uint8_t *p);
uint16_t Modbus_CRC16(uint8_t *buf, uint16_t len);
void SendEMRStatus(void);
void UART_SendPacket(uint8_t cmd, uint8_t *data, uint8_t len);
void SetTimer(uint16_t sec);
void SetSpeed(uint8_t speed);
void SetSlope(uint8_t slope);
void StartMotor(void);
void StopMotor(void);
void PauseMotor(void);
void SetLocation(uint8_t location);         


#endif /* INC_UART_H_ */
