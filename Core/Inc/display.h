/*
 * display.h
 *
 *  Created on: Jan 5, 2026
 *      Author: user
 */

#ifndef INC_DISPLAY_H_
#define INC_DISPLAY_H_

#include "main.h"
#include "uart.h"


uint8_t ttl7447(uint8_t num);
void DisplayFND(uint8_t fnd, uint8_t location);
void counter0to9999(uint8_t num[4], uint32_t tick);
void count_time(uint8_t num[4], uint32_t tick);
void DisplayTimeMMSS(uint16_t total_seconds);
void DisplayFND_All(uint8_t *count, uint8_t dot_state);
#endif /* INC_DISPLAY_H_ */
