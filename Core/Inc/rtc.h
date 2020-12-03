/*
 * rtc.h
 *
 *  Created on: 20 Nov 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_RTC_H_
#define INC_RTC_H_

#include <stdint.h>
#include "main.h"

typedef enum
{
  Second= 0,
  Minute= 1,
  Hour= 2,
  Day= 3,
  Month= 4,
}RTC_TickTypeTypeDef;

typedef struct
{
  uint8_t second;
  uint8_t minute;
  uint8_t hour;
  uint8_t date;
}RTC_TickMarkerTypeDef;

void RTC_Init(void);
void RTC_DisableSecondsTick(void);
uint32_t RTC_GetSecondsTick(void);
void RTC_RequestSecondsTick(uint16_t _ticks);
void RTC_EnableLogTick(RTC_TickTypeTypeDef _tickType, RTC_TickMarkerTypeDef _tickMarker);
uint32_t RTC_GetLogTick(void);
void RTC_DisableLogTick(void);
void RTC_UpdateTime(uint8_t date,uint8_t month,uint8_t  year,uint8_t hour,uint8_t minute,uint8_t second);
void RTC_ConfigureWakeupTimerInMs(uint32_t _period);
void RTC_DisableWakeupTimer(void);

#endif /* INC_RTC_H_ */
