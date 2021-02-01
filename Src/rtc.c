/*
 * rtc.c
 *
 *  Created on: 16 Dec 2020
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "rtc.h"
#include "utili.h"

RTC_TaskSleepInfo_TypeDef pTaskSleepInfo[MAX_TASKID];
__IO static uint32_t ulAlarmATick= 0;


static void RTC_Disable(void)
{
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_ALMA_Disable(RTC);
	LL_RTC_ALMB_Disable(RTC);
	LL_RTC_WAKEUP_Disable(RTC);
	LL_RTC_ClearFlag_ALRA(RTC);
	LL_RTC_ClearFlag_ALRB(RTC);
	LL_RTC_ClearFlag_WUT(RTC);
	LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_17| LL_EXTI_LINE_20);/* clear exti line 17(alarm) and 20(wakeup timer) -- this connect to nvic*/
	LL_RTC_EnableWriteProtection(RTC);
}

void RTC_Init(void)
{
	LL_RTC_InitTypeDef RTC_InitStruct;
	LL_RTC_TimeTypeDef RTC_TimeStruct;
	LL_RTC_DateTypeDef RTC_DateStruct;


	/*Due diligent since RTC is a bit tricky. They might not even stop when reset.
	* The problem faced was WUT not restarted after reset with power on. Possibly stucked at isr flag.
	* Refer datasheet:
	* "System reset, as well as low-power modes (Sleep, Stop and Standby) have no influence on the wakeup timer."
	*/
	RTC_Disable();

	/* Peripheral clock enable */

	LL_RCC_EnableRTC();
	if(SUCCESS!= LL_RTC_DeInit(RTC)) /*De-Initializes the RTC registers to their default reset values, except RTC Clock source and RTC Backup Data*/
	{
		/* Initialization Error */
	}

	/**Initialize RTC and set the Time and Date*/
	RTC_InitStruct.HourFormat= 		RTC_CFG_HOUR_FORMAT;
	RTC_InitStruct.AsynchPrescaler= RTC_CFG_ASYNCH_PREDIV;
	RTC_InitStruct.SynchPrescaler= 	RTC_CFG_SYNCH_PREDIV;
	LL_RTC_Init(RTC, &RTC_InitStruct);

	/**Initialize RTC and set the Time and Date, if not initialized yet*/
	if(RTC_CFG_BKP_REG_VALUE!= LL_RTC_BAK_GetRegister(RTC, RTC_CFG_BKP_REG))
	{
		RTC_TimeStruct.Hours= 	RTC_CFG_DFT_HOURS;
		RTC_TimeStruct.Minutes= RTC_CFG_DFT_MINUTES;
		RTC_TimeStruct.Seconds= RTC_CFG_DFT_SECONDS;
		LL_RTC_TIME_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_TimeStruct);

		RTC_DateStruct.WeekDay= RTC_CFG_DFT_WEEKDAY;
		RTC_DateStruct.Day= 	RTC_CFG_DFT_DAY;
		RTC_DateStruct.Month= 	RTC_CFG_DFT_MONTH;
		RTC_DateStruct.Year= 	RTC_CFG_DFT_YEAR;
		LL_RTC_DATE_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_DateStruct);

		LL_RTC_BAK_SetRegister(RTC, RTC_CFG_BKP_REG, RTC_CFG_BKP_REG_VALUE);
	}
}

static bool RTC_isLeapYear(uint16_t _year)
{
    return (((_year% 4)== 0)&& ((_year% 100)!= 0)) || ((_year% 400)== 0);
}

static uint16_t RTC_daysInYear(uint8_t _day, uint8_t _mon, uint16_t _year)
{
    static const uint16_t _days[2][13]=
    {
        {0, 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334},
        {0, 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335}
    };
    uint8_t _leap= (true== RTC_isLeapYear(_year))? 1: 0;

    return _days[_leap][_mon]+ _day;
}

uint64_t RTC_GetTick_100us(void)
{
	UTILI_WaitRTCSync();/*wait for sync*/

	/*TODO: optimize this if needed*/
	__IO float _subseconds= (LL_RTC_GetSynchPrescaler(RTC)- LL_RTC_TIME_GetSubSecond(RTC))/ ((LL_RTC_GetSynchPrescaler(RTC)+ 1)/ 1.0);
	uint32_t _sec= UTILI_BCDToBin(LL_RTC_TIME_GetSecond(RTC));
	uint32_t _min= UTILI_BCDToBin(LL_RTC_TIME_GetMinute(RTC));
	uint32_t _hour= UTILI_BCDToBin(LL_RTC_TIME_GetHour(RTC));
	uint32_t _day= UTILI_BCDToBin(LL_RTC_DATE_GetDay(RTC));
	uint32_t _month= UTILI_BCDToBin(LL_RTC_DATE_GetMonth(RTC));
	uint32_t _year= UTILI_BCDToBin(LL_RTC_DATE_GetYear(RTC));
	uint32_t _daysInYear= RTC_daysInYear(_day, _month, 2000+ _year);
	_year+= 100;

	uint64_t  _timestamp;
	_timestamp= _sec;
	_timestamp+= (_min* 60);
	_timestamp+= (_hour* 3600);
	_timestamp+= (_daysInYear* 86400);
	_timestamp+= ((_year-70)* 31536000);
	_timestamp+= (((_year-69)/4)* 86400);
	_timestamp-= (((_year-1)/100)* 86400);
	_timestamp+= (((_year+299)/400)* 86400);

	_timestamp*= 10000;/*seconds to 100us*/
	_timestamp+= (_subseconds* 10000.0);/*seconds to 100us*/

	return _timestamp;
}

uint64_t RTC_GetTick_Milisecond(void)
{
	return RTC_GetTick_100us()/ 10;
}

#define RTC_WKUP_CFG_NVIC_WKUP_PRIORITY		MGT_CFGLPTIM2_PRIORITY
#define RTC_WKUP_CFG_PRESCALER				LL_LPTIM_PRESCALER_DIV1
#define RTC_WKUP_CFG_MIN_PERIOD				10
#define RTC_WKUP_CFG_DEFAULT_NEXT_REQUEST	0x10000

__IO static uint64_t ulTickMultiplier= 0;//10518984(10 years of 30secs);
__IO static uint32_t ulMinPeriod= 0;
__IO static uint64_t ulCurrRequest= 0x10000;
__IO static uint64_t ulCurrRequestTimestamp= 0;
__IO static uint64_t ulNextRequest= 0x10000;

void RTC_WKUP_Init(void)
{
	/*WKUP RTC interrupt Init */
	LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_20);
	LL_EXTI_EnableRisingTrig_0_31(LL_EXTI_LINE_20);
	NVIC_SetPriority(RTC_WKUP_IRQn, RTC_CFG_NVIC_WKUP_PRIORITY);
	NVIC_EnableIRQ(RTC_WKUP_IRQn);

	RTC_WKUP_SetMinPeriod();
}

void RTC_WKUP_SetMinPeriod(void)
{
	ulMinPeriod= RTC_GetTick_Milisecond();
	ulCurrRequest= 0x1000UL;
	RTC_WKUP_RequestAwakeTick(ulCurrRequest- 1);/*dummy request to activate the function call*/
	ulMinPeriod= RTC_GetTick_Milisecond()- ulMinPeriod;
	ulMinPeriod= (RTC_WKUP_CFG_MIN_PERIOD>= ulMinPeriod)? RTC_WKUP_CFG_MIN_PERIOD: ulMinPeriod;
}

void RTC_WKUP_SetMs(uint32_t _periodMs)
{
	uint64_t _period= ((_periodMs* 32768UL)/ (16* 1000UL))- 1;
	if(0xFFFF< _period)
	{
		_period= 0xFFFF;
	}

	LL_RTC_DisableWriteProtection(RTC);

	LL_RTC_WAKEUP_Disable(RTC);/* Disable wake up timer to modify it */
	while(1!= LL_RTC_IsActiveFlag_WUTW(RTC))/* Wait until it is allow to modify wake up reload value */
	{
	}
	LL_RTC_WAKEUP_SetAutoReload(RTC, _period);
	LL_RTC_WAKEUP_SetClock(RTC, LL_RTC_WAKEUPCLOCK_DIV_16);
	/* Enable wake up counter and wake up interrupt */
	LL_RTC_WAKEUP_Enable(RTC);
	LL_RTC_EnableIT_WUT(RTC);
	LL_RTC_ClearFlag_WUT(RTC);

	LL_RTC_EnableWriteProtection(RTC);
}

void RTC_WKUP_RequestAwakeTick(uint32_t _requestMs)
{
	//_requestMs= (_requestMs> 0x10000)? 0x10000: _requestMs;
	uint64_t ulCurrRequestRemaining= (ulCurrRequest- (RTC_GetTick_Milisecond()- ulCurrRequestTimestamp));

	if((_requestMs< ulCurrRequestRemaining)|| (ulMinPeriod>= ulCurrRequestRemaining))
	{
		ulCurrRequest= _requestMs;

		RTC_WKUP_SetMs(ulCurrRequest);
	}
	else
	{
		if((_requestMs- ulCurrRequestRemaining)< ulNextRequest)
		{
			ulNextRequest= (_requestMs- ulCurrRequestRemaining);
		}
	}
}

bool RTC_WKUP_IsAwake(MGT_TaskIDTypeDef _taskId)
{
	uint64_t _currTick= RTC_GetTick_Milisecond();

	if(_currTick>= (pMGT_TaskInfo[_taskId].sleepTimestamp+ pMGT_TaskInfo[_taskId].sleepPeriod))
	{
		return true;
	}
	else
	{
		RTC_WKUP_RequestAwakeTick(pMGT_TaskInfo[_taskId].sleepPeriod- (_currTick- pMGT_TaskInfo[_taskId].sleepTimestamp));
	}
	return false;
}

void RTC_WKUP_Sleep(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs)
{
	pMGT_TaskInfo[_taskId].sleepTimestamp= RTC_GetTick_Milisecond();
	pMGT_TaskInfo[_taskId].sleepPeriod= _periodMs;
	(void)RTC_WKUP_IsAwake(_taskId); /*call once to initiate sleep*/
}

void RTC_WKUP_EventCallback(void)
{
	RTC_WKUP_Disable();
	DBG_Print("ulCurrRequest : %u, ulNextRequest : %u .\r\n", (uint32_t)ulCurrRequest, (uint32_t)ulNextRequest);
	ulCurrRequest= ulNextRequest;
	ulNextRequest= RTC_WKUP_CFG_DEFAULT_NEXT_REQUEST;
	RTC_WKUP_SetMs(ulCurrRequest);
}

void RTC_WKUP_Disable(void)
{
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_WAKEUP_Disable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
}

void RTC_WaitSync(void)
{
	__IO uint32_t _timeout= 500;
	while((0U!= _timeout)&& (0== LL_RTC_IsActiveFlag_RS(RTC)))/*wait for sync*/
	{
		_timeout-= (1U== LL_SYSTICK_IsActiveCounterFlag())? 1: 0;/*every systick*/
	}

	if(0== _timeout)
	{
		/*this works only second round. TODO:investigate why*/
		LL_RTC_DisableWriteProtection(RTC); /* Disable the write protection for RTC registers */
		if (LL_RTC_EnterInitMode(RTC) != ERROR)
		{
			LL_RTC_DisableInitMode(RTC);
		}
		LL_RTC_EnableWriteProtection(RTC);/* Enable the write protection for RTC registers */
	}
}

void RTC_UpdateDateTime(uint8_t date, uint8_t month, uint8_t  year, uint8_t hour, uint8_t minute, uint8_t second)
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

void RTC_ConfigureWakeupTimerInMs(uint32_t _period)
{

}

void RTC_AlarmA_Enable(RTC_TickType_TypeDef _tickType, RTC_AlarmStartMarker_TypeDef _alarmStartMarker)
{
	LL_RTC_AlarmTypeDef RTC_AlarmStruct;

	RTC_AlarmA_Disable();

	LL_RTC_ALMA_StructInit(&RTC_AlarmStruct);/*default value*/
	RTC_AlarmStruct.AlarmTime.Hours= _alarmStartMarker.hour;
	RTC_AlarmStruct.AlarmTime.Minutes= _alarmStartMarker.minute;
	RTC_AlarmStruct.AlarmTime.Seconds= _alarmStartMarker.second;
	RTC_AlarmStruct.AlarmDateWeekDay= _alarmStartMarker.date;

	switch(_tickType)
	{
		case Second:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMA_MASK_ALL;
			break;

		case Minute:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMA_MASK_DATEWEEKDAY| LL_RTC_ALMA_MASK_HOURS| LL_RTC_ALMA_MASK_MINUTES;
			break;

		case Hour:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMA_MASK_DATEWEEKDAY| LL_RTC_ALMA_MASK_HOURS;
			break;

		case Day:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMA_MASK_DATEWEEKDAY;
			break;

		case Month:
			RTC_AlarmStruct.AlarmMask = LL_RTC_ALMA_MASK_NONE;
			break;
	}

	LL_RTC_ALMA_Init(RTC, LL_RTC_FORMAT_BCD, &RTC_AlarmStruct);

	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */

	LL_RTC_ALMA_Enable(RTC);
	LL_RTC_ClearFlag_ALRA(RTC);
	LL_RTC_EnableIT_ALRA(RTC);

	/* RTC Alarm Interrupt Configuration: EXTI configuration */
	LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_18);
	LL_EXTI_EnableRisingTrig_0_31(LL_EXTI_LINE_18);
	NVIC_SetPriority(RTC_Alarm_IRQn, MGT_CFG_RTC_PRIORITY);
	NVIC_EnableIRQ(RTC_Alarm_IRQn);

	LL_RTC_EnableWriteProtection(RTC);
}

void RTC_AlarmA_Callback(void)
{
	++ulAlarmATick;
}

uint32_t RTC_AlarmA_GetTick(void)
{
	return ulAlarmATick;
}

void RTC_AlarmA_Disable(void)
{
	LL_RTC_DisableWriteProtection(RTC);
	LL_RTC_DisableIT_ALRB(RTC);
	LL_RTC_ALMA_Disable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
}

