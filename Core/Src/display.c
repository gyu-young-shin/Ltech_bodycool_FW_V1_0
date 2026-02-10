/*
 * display.c
 *
 *  Created on: Jan 5, 2026
 *      Author: user
 */

#include "display.h"




uint8_t ttl7447(uint8_t num)
{
    switch (num)
    {
    case 0: return 0xC0;
    case 1: return 0xF9;
    case 2: return 0xA4;
    case 3: return 0xB0;
    case 4: return 0x99;
    case 5: return 0x92;
    case 6: return 0x82;
    case 7: return 0xD8;
    case 8: return 0x80;
    case 9: return 0x90;
    default: return 0xFF;
    }
}

uint8_t fnd_with_dot(uint8_t num, uint8_t dot_on)
{
    uint8_t val = ttl7447(num);

    if (dot_on)
        val &= 0x7F;   // DP ON (bit7 = 0)
    else
        val |= 0x80;   // DP OFF (bit7 = 1)

    return val;
}


void DisplayFND(uint8_t fnd, uint8_t location)
{

  HAL_GPIO_WritePin(RCK_GPIO_Port, RCK_Pin, 0); // latch clock pin off

  uint16_t data = 0;
  data = fnd << 8;
  data |= 1 << (location - 1);

  // for example, to display 1 to first FND
  // MSB 1111 1001 dddd 0001 LSB	(d means don't care)

  for (int i = 0; i < 16; i++)
  {

    if (data >> (15 - i) & 1)
    {                                                   // MSB first in
      HAL_GPIO_WritePin(SER_GPIO_Port, SER_Pin, 1); // Data line
    }
    else
    {
      HAL_GPIO_WritePin(SER_GPIO_Port, SER_Pin, 0); // Data line
    }

    HAL_GPIO_WritePin(SCK_GPIO_Port, SCK_Pin, 1); // shift clock pin on
    HAL_GPIO_WritePin(SCK_GPIO_Port, SCK_Pin, 0); // shift clock pin off
  }

  HAL_GPIO_WritePin(RCK_GPIO_Port, RCK_Pin, 1); // latch clock pin on
}

void counter0to9999(uint8_t num[4], uint32_t tick)
{
  num[0] = (tick % 10000) / 1000;
  num[1] = (tick % 1000) / 100;
  num[2] = (tick % 100) / 10;
  num[3] = tick % 10;
}

void count_time(uint8_t num[4], uint32_t tick)
{
  num[3] = (tick % 60) % 10;
  num[2] = (tick % 60) / 10;
  num[1] = ((tick % 3600) / 60) % 10;
  num[0] = ((tick % 3600) / 60) / 10;
}

void DisplayTimeMMSS(uint16_t total_seconds)
{
    // uint8_t count[4];

    uint8_t minutes = total_seconds / 60;
    uint8_t seconds = total_seconds % 60;

    tiemr_count[0] = minutes / 10;
    tiemr_count[1] = minutes % 10;
    tiemr_count[2] = seconds / 10;
    tiemr_count[3] = seconds % 10;

    //DisplayFND_All(count);
}



void DisplayFND_All(uint8_t *count, uint8_t dot_state)
{
    DisplayFND(fnd_with_dot(count[0], dot_state), 1);  // 1000's
    DisplayFND(fnd_with_dot(count[1], dot_state), 2);  // 100's
    DisplayFND(fnd_with_dot(count[2], dot_state), 3);  // 10's
    DisplayFND(fnd_with_dot(count[3], dot_state), 4);  // 1's
}


void Buzzer_CON(uint8_t on_off)
{
    if(on_off)
    {
        HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
    }
}