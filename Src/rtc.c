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

//	/*WKUP RTC interrupt Init */
//	LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_20);
//	LL_EXTI_EnableRisingTrig_0_31(LL_EXTI_LINE_20);
//	NVIC_SetPriority(RTC_WKUP_IRQn, RTC_CFG_NVIC_WKUP_PRIORITY);
//	NVIC_EnableIRQ(RTC_WKUP_IRQn);
}

__IO static uint32_t ulWKUPCurrTick= 0;
__IO static uint32_t ulWKUPCurrRequest= 0x10000;
__IO static uint32_t ulWKUPNextRequest= 0x10000;

void RTC_WKUP_SetMs(uint32_t _periodMs)
{
	LL_RTC_DisableWriteProtection(RTC);

	LL_RTC_WAKEUP_Disable(RTC);/* Disable wake up timer to modify it */
	while(1!= LL_RTC_IsActiveFlag_WUTW(RTC))/* Wait until it is allow to modify wake up reload value */
	{
	}
	LL_RTC_WAKEUP_SetAutoReload(RTC, ((_periodMs* 32768)/ (16* 1000))- 1);
	LL_RTC_WAKEUP_SetClock(RTC, LL_RTC_WAKEUPCLOCK_DIV_16);
	/* Enable wake up counter and wake up interrupt */
	LL_RTC_WAKEUP_Enable(RTC);
	LL_RTC_EnableIT_WUT(RTC);
	LL_RTC_ClearFlag_WUT(RTC);

	LL_RTC_EnableWriteProtection(RTC);
}

void RTC_WKUP_Disable(void)
{
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_WAKEUP_Disable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
}

void RTC_WKUP_RequestAwakeTick(uint32_t _requestMs)
{
	if(_requestMs< ulWKUPCurrRequest)
	{
		ulWKUPCurrRequest= _requestMs;

		RTC_WKUP_SetMs(ulWKUPCurrRequest);
	}
	else
	{
		if((_requestMs- ulWKUPCurrRequest)< ulWKUPNextRequest)
		{
			ulWKUPNextRequest= (_requestMs- ulWKUPCurrRequest);
		}
	}
}

void RTC_WKUP_EventCallback(void)
{
	RTC_WKUP_Disable();
	ulWKUPCurrTick+= ulWKUPCurrRequest;
	ulWKUPCurrRequest= ulWKUPNextRequest;
	ulWKUPNextRequest= 0x10000;
	RTC_WKUP_SetMs(ulWKUPCurrRequest);
}

void RTC_WKUP_Sleep(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs)
{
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

