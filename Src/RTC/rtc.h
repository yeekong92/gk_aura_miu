/*
 * rtc.h
 *
 *  Created on: 20 Nov 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef INC_RTC_H_
#define INC_RTC_H_

#include "main.h"

typedef enum
{
  SECOND_TickType= 0,
  MINUTE_TickType= 1,
  HOUR_TickType= 2,
  DAY_TickType= 3,
  MONTH_TickType= 4,
}RTC_TickType_t;

typedef struct
{
  uint8_t second;
  uint8_t minute;
  uint8_t hour;
  uint8_t date;
}RTC_AlarmStartMarker_t;

#define RTC_CFG_HOUR_FORMAT		LL_RTC_HOURFORMAT_24HOUR
#define RTC_CFG_ASYNCH_PREDIV  	127//0
#define RTC_CFG_SYNCH_PREDIV	255//32767

#define RTC_CFG_DFT_HOURS		config.system.hours
#define RTC_CFG_DFT_MINUTES		config.system.minutes
#define RTC_CFG_DFT_SECONDS		config.system.seconds
#define RTC_CFG_DFT_WEEKDAY		config.system.weekday
#define RTC_CFG_DFT_DAY			config.system.day
#define RTC_CFG_DFT_MONTH		config.system.month
#define RTC_CFG_DFT_YEAR		config.system.year

#define RTC_CFG_BKP_REG					LL_RTC_BKP_DR0
#define RTC_CFG_BKP_REG_PULSECNTR		LL_RTC_BKP_DR1
#define RTC_CFG_BACKUP_REG_PC			LL_RTC_BKP_DR2/*PC value when latest hardfault happened*/
#define RTC_CFG_BACKUP_REG_RESET		LL_RTC_BKP_DR3/*MSword is failsave count, LSW is hardfault count*/
#define RTC_CFG_BACKUP_REG_OTHER		LL_RTC_BKP_DR4

#define RTC_CFG_BKP_REG_VALUE			0x32F2
#define RTC_CFG_NVIC_WKUP_PRIORITY		0x00

void RTC_Init(void);
uint64_t RTC_GetTick_100us(void);
uint64_t RTC_GetTick_Milisecond(void);
void RTC_WaitSync(void);
void RTC_DateTime_GetBCD(uint8_t *_date, uint8_t *_month, uint8_t  *_year, uint8_t *_hour, uint8_t *_minute, uint8_t *_second);
void RTC_DateTime_GetBin(uint8_t *_date, uint8_t *_month, uint8_t  *_year, uint8_t *_hour, uint8_t *_minute, uint8_t *_second);
void RTC_DateTime_Update(uint8_t _weekday, uint8_t _date, uint8_t _month, uint8_t  _year, uint8_t _hour, uint8_t _minute, uint8_t _second);/*BCD*/

#endif /* INC_RTC_H_ */
