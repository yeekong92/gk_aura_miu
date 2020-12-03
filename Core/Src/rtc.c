/*
 * rtc.c
 *
 *  Created on: 20 Nov 2020
 *      Author: muhammad.ahmad@georgekent.net
 */
#include "rtc.h"
//#include "configuration.h"
#include "utili.h"

__IO uint32_t ulSecondsTick= 0;
__IO uint32_t ulSecondsTickLimit= 0;
__IO uint32_t ulLogTick= 0;

static void RTC_EnableSecondsTick(void);

void RTC_Init(void)
{
	/*Due diligent since RTC is a bit tricky. They might not even stop when reset.
	 * The problem faced was WUT not restarted after reset with power on. Possibly stucked at isr flag.
	 * Refer datasheet:
	 * "System reset, as well as low-power modes (Sleep, Stop and Standby) have no influence on the wakeup timer."
	 */
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_ALMA_Disable(RTC);
	LL_RTC_ALMB_Disable(RTC);
	LL_RTC_WAKEUP_Disable(RTC);
	LL_RTC_ClearFlag_ALRA(RTC);
	LL_RTC_ClearFlag_ALRB(RTC);
	LL_RTC_ClearFlag_WUT(RTC);
	LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_17| LL_EXTI_LINE_20);/* clear exti line 17(alarm) and 20(wakeup timer) -- this connect to nvic*/
	LL_RTC_EnableWriteProtection(RTC);

	LL_EXTI_InitTypeDef EXTI_InitStruct;
	LL_RTC_InitTypeDef RTC_InitStruct;
	LL_RTC_TimeTypeDef RTC_TimeStruct;
	LL_RTC_DateTypeDef RTC_DateStruct;

	/* Peripheral clock enable */
	LL_RCC_EnableRTC();

	/* RTC interrupt Init */
	NVIC_SetPriority(RTC_IRQn, RTC_PRIORITY);
	NVIC_EnableIRQ(RTC_IRQn);

	EXTI_InitStruct.Line_0_31 = LL_EXTI_LINE_17| LL_EXTI_LINE_20;/* enable exti line 17(alarm) and 20(wakeup timer) -- this connect to nvic*/
	EXTI_InitStruct.LineCommand = ENABLE;
	EXTI_InitStruct.Mode = LL_EXTI_MODE_IT;
	EXTI_InitStruct.Trigger = LL_EXTI_TRIGGER_RISING;
	LL_EXTI_Init(&EXTI_InitStruct);

	/**Initialize RTC and set the Time and Date*/
	RTC_InitStruct.HourFormat = LL_RTC_HOURFORMAT_24HOUR;
	RTC_InitStruct.AsynchPrescaler = 0;//127;
	RTC_InitStruct.SynchPrescaler = 32767;//255;
	LL_RTC_Init(RTC, &RTC_InitStruct);

	/**Initialize RTC and set the Time and Date */
	if(LL_RTC_BAK_GetRegister(RTC, CONFIG_BKP_REG_RTC) != 0x32F2)
	{
		RTC_TimeStruct.Hours = config.rtc.hours;
		RTC_TimeStruct.Minutes = config.rtc.minutes;
		RTC_TimeStruct.Seconds = config.rtc.seconds;
		LL_RTC_TIME_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_TimeStruct);

		RTC_DateStruct.WeekDay = config.rtc.weekday;
		RTC_DateStruct.Day = config.rtc.day;
		RTC_DateStruct.Month = config.rtc.month;
		RTC_DateStruct.Year = config.rtc.year;
		LL_RTC_DATE_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_DateStruct);

		LL_RTC_BAK_SetRegister(RTC,CONFIG_BKP_REG_RTC,0x32F2);
	}

  	/* ALARM A - used as communication timeout counter(init here, start/stop by demand) */
	/* ALARM B - used as log tick (init by user config)*/
	/* WakeUp timer is for LC sensor sampling tick (no init, start by demand)*/

	/* deactivate alarm before we can set them*/
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_ALMA_Disable(RTC);/*need to be disabled before alarm is set*/
	LL_RTC_DisableIT_ALRA(RTC);
	while(0== LL_RTC_IsActiveFlag_ALRAW(RTC))/*wait till alarm is active*/
	{

	}
	LL_RTC_ALMB_Disable(RTC);/*need to be disabled before alarm is set*/
	LL_RTC_DisableIT_ALRB(RTC);
	while(0== LL_RTC_IsActiveFlag_ALRBW(RTC))/*wait till alarm is active*/
	{

	}
	LL_RTC_EnableWriteProtection(RTC);

	LL_RTC_AlarmTypeDef RTC_AlarmStruct;

	LL_RTC_ALMA_StructInit(&RTC_AlarmStruct);/*default value*/
	RTC_AlarmStruct.AlarmMask= LL_RTC_ALMA_MASK_ALL; /* Alarm is every seconds */
	LL_RTC_ALMA_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_AlarmStruct);
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_EnableIT_ALRA(RTC);
	LL_RTC_EnableWriteProtection(RTC);

	if(0!= ulLogTick)
	{
		ulLogTick= 0;
	}
}

void RTC_AlarmAEventCallback(void)
{
	++ulSecondsTick;
	if(ulSecondsTickLimit== ulSecondsTick)
	{
		RTC_DisableSecondsTick();
	}
}

static void RTC_EnableSecondsTick(void)
{
	LL_RTC_DisableWriteProtection(RTC);
	LL_RTC_ALMA_Enable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
}

void RTC_DisableSecondsTick(void)
{
	LL_RTC_DisableWriteProtection(RTC);
	LL_RTC_ALMA_Disable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
}

uint32_t RTC_GetSecondsTick(void)
{
	return ulSecondsTick;
}

void RTC_RequestSecondsTick(uint16_t _ticks)
{
	uint32_t _temp= ulSecondsTick+ _ticks;
	if(_temp> ulSecondsTickLimit) //check if someone might requested bigger ticks previously
	{
		ulSecondsTickLimit= ulSecondsTick+ _ticks;
		RTC_EnableSecondsTick();
	}
}

void RTC_AlarmBEventCallback(void)
{
	++ulLogTick;
}

void RTC_EnableLogTick(RTC_TickTypeTypeDef _tickType, RTC_TickMarkerTypeDef _tickMarker)
{
	LL_RTC_AlarmTypeDef RTC_AlarmStruct;

	RTC_DisableLogTick();

	LL_RTC_ALMB_StructInit(&RTC_AlarmStruct);/*default value*/
	RTC_AlarmStruct.AlarmTime.Hours= _tickMarker.hour;
	RTC_AlarmStruct.AlarmTime.Minutes= _tickMarker.minute;
	RTC_AlarmStruct.AlarmTime.Seconds= _tickMarker.second;
	RTC_AlarmStruct.AlarmDateWeekDay= _tickMarker.date;

	switch(_tickType)
	{
		case Second:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMB_MASK_ALL;
			break;

		case Minute:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMB_MASK_DATEWEEKDAY| LL_RTC_ALMB_MASK_HOURS| LL_RTC_ALMB_MASK_MINUTES;
			break;

		case Hour:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMB_MASK_DATEWEEKDAY| LL_RTC_ALMB_MASK_HOURS;
			break;

		case Day:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMB_MASK_DATEWEEKDAY;
			break;

		case Month:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMB_MASK_NONE;
			break;
	}

	LL_RTC_ALMB_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_AlarmStruct);
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_EnableIT_ALRB(RTC);
	LL_RTC_ALMB_Enable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
}

uint32_t RTC_GetLogTick(void)
{
	return ulLogTick;
}

void RTC_DisableLogTick(void)
{
	LL_RTC_DisableWriteProtection(RTC);
	LL_RTC_DisableIT_ALRB(RTC);
	LL_RTC_ALMB_Disable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
}

void RTC_UpdateTime(uint8_t date,uint8_t month,uint8_t  year,uint8_t hour,uint8_t minute,uint8_t second )
{
	LL_RTC_TimeTypeDef RTC_TimeStruct;
	LL_RTC_DateTypeDef RTC_DateStruct;

	RTC_DateStruct.WeekDay  = 0x01;
	RTC_DateStruct.Day      = date;
	RTC_DateStruct.Month    = month;
	RTC_DateStruct.Year     = year;
	RTC_TimeStruct.Hours    = hour;
	RTC_TimeStruct.Minutes  = minute;
	RTC_TimeStruct.Seconds  = second;

	LL_RTC_TIME_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_TimeStruct);
	LL_RTC_DATE_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_DateStruct);
}

static uint32_t ulMinWUTPeriod= 0xFFFF;
static uint32_t ulWUTTimestamp;

void RTC_WUTEventCallback(void)
{
	RTC_DisableWakeupTimer();
}

/* Note RTC */
/* Setting the Wake up time to 32Hz (1/32 = 0.03125s)
RTC_WAKEUPCLOCK_RTCCLK_DIV = RTCCLK_DIV16= 16 ->can go up to 32 seconds
Wakeup Time Base = 16 /(~32.768KHz) = ~0,48828 ms
RTC_WAKEUPCLOCK_RTCCLK_DIV = RTCCLK_DIV4= 4 ->can go up to 8 seconds
Wakeup Time Base = 4 /(~32.768KHz) = ~0,122070 ms
RTC_WAKEUPCLOCK_RTCCLK_DIV = RTCCLK_DIV2= 2 ->can go up to 4 seconds
Wakeup Time Base = 2 /(~32.768KHz) = ~0,061035 ms
*/
void RTC_ConfigureWakeupTimerInMs(uint32_t _period)
{
#if ENABLE_LCSENSE == 0 /*if LCSense will do a periodic wakeup, thus we don't change it's period. Make sure all peripheral using second timer instead of milisecond.*/
	_period= ((_period* 100000)/ 48828);/*resolution is 0.48828ms, +1 just to make it more, not less than requested*/
	if(0!= (_period% 48828))
	{
		_period+= 1;
	}

	if(_period> 0x10000)
	{
		_period= 0x10000;
	}
	else if(4>= _period)
	{
		_period= 5;/*for div16, resolution is 488.28us, but minimum time base is 2*(488.28us), but on 4Mhz if we set less than 5, the mcu might not even wakeup. maybe timeout occur even while setting up the clock.*/
	}

	//_period-= 1;/*-1 as per datasheet*/

	if((ulMinWUTPeriod- (UTILI_msTimDiffFromNow(ulWUTTimestamp)/2))> _period)/*we set the smallest ones(roughly). 488us= 1ms/2*/
	{
		LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
		LL_RTC_WAKEUP_Disable(RTC);
		while(0== LL_RTC_IsActiveFlag_WUTW(RTC))
		{
		}
		LL_RTC_WAKEUP_SetAutoReload(RTC, _period- 1);/*resolution is 0.48828ms, +1 just to make it more, not less than requested*/
		LL_RTC_WAKEUP_SetClock(RTC, LL_RTC_WAKEUPCLOCK_DIV_16);
		LL_RTC_EnableIT_WUT(RTC);
		LL_RTC_WAKEUP_Enable(RTC);
		LL_RTC_EnableWriteProtection(RTC);

		ulMinWUTPeriod= _period;
		ulWUTTimestamp= UTILI_msTimeStamp();
	}
#endif
}

void RTC_DisableWakeupTimer(void)
{
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_WAKEUP_Disable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
	ulMinWUTPeriod= 0xFFFF;
}



