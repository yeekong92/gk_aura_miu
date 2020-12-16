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

typedef struct
{
  uint32_t sleepTimestamp;
  uint32_t sleepPeriod;
}RTC_TaskSleepInfoTypeDef;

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

#define RTC_CFG_HOUR_FORMAT		LL_RTC_HOURFORMAT_24HOUR
#define RTC_CFG_ASYNCH_PREDIV  	127//0
#define RTC_CFG_SYNCH_PREDIV	255//32767

#define RTC_CFG_DFT_HOURS		00
#define RTC_CFG_DFT_MINUTES		00
#define RTC_CFG_DFT_SECONDS		00
#define RTC_CFG_DFT_WEEKDAY		1
#define RTC_CFG_DFT_DAY			1
#define RTC_CFG_DFT_MONTH		1
#define RTC_CFG_DFT_YEAR		21

#define RTC_CFG_BKP_REG					LL_RTC_BKP_DR0
#define RTC_CFG_BKP_REG_PULSECNTR		LL_RTC_BKP_DR1
#define RTC_CFG_BACKUP_REG_PC			LL_RTC_BKP_DR2/*PC value when latest hardfault happened*/
#define RTC_CFG_BACKUP_REG_RESET		LL_RTC_BKP_DR3/*MSword is failsave count, LSW is hardfault count*/
#define RTC_CFG_BACKUP_REG_OTHER		LL_RTC_BKP_DR4

#define RTC_CFG_BKP_REG_VALUE			0x32F2
#define RTC_CFG_NVIC_WKUP_PRIORITY		0x00

#endif /* INC_RTC_H_ */
