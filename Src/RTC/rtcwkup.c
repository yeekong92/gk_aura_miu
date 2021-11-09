/*
 * rtcwkup.c
 *
 *  Created on: 2 Feb 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "rtcwkup.h"

static void RTCWKUP_SetMinPeriod(void);
static void RTCWKUP_SetMs(uint32_t _periodMs);
static void RTCWKUP_RequestAwakeTick(uint32_t _requestMs);

__IO static uint64_t ulTickMultiplier= 0;//10518984(10 years of 30secs);
__IO static uint32_t ulMinPeriod= 0;
__IO static uint64_t ulCurrRequest= 0x10000;
__IO static uint64_t ulCurrRequestTimestamp= 0;
__IO static uint64_t ulNextRequest= 0x10000;

uint64_t RTCWKUP_GetCurrRequest(void)
{
	return ulCurrRequest;
}
uint64_t RTCWKUP_GetNextRequest(void)
{
	return ulNextRequest;
}

void RTCWKUP_Init(void)
{
	RTC_Init();

	/*WKUP RTC interrupt Init */
	LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_20);
	LL_EXTI_EnableRisingTrig_0_31(LL_EXTI_LINE_20);
	NVIC_SetPriority(RTC_WKUP_IRQn, SYS_CFG_RTCWKUP_PRIORITY);
	NVIC_EnableIRQ(RTC_WKUP_IRQn);

	RTCWKUP_SetMinPeriod();
}

static void RTCWKUP_SetMinPeriod(void)
{
	ulMinPeriod= RTC_GetTick_Milisecond();
	ulCurrRequest= 0x1000UL;
	RTCWKUP_RequestAwakeTick(ulCurrRequest- 1);/*dummy request to activate the function call*/
	ulMinPeriod= RTC_GetTick_Milisecond()- ulMinPeriod;
	ulMinPeriod= (RTCWKUP_CFG_MIN_PERIOD>= ulMinPeriod)? RTCWKUP_CFG_MIN_PERIOD: ulMinPeriod;
}

static void RTCWKUP_SetMs(uint32_t _periodMs)
{
	__IO uint32_t _timeout= 500;
	uint64_t _period= ((_periodMs* 32768UL)/ (16* 1000UL))- 1;
	if(0xFFFF< _period)
	{
		_period= 0xFFFF;
	}

	/*TODO: scrutinize this as this was ported from L0 mcu*/
	if(_period> (0x10000- 5))
	{
		_period= (0x10000- 5); /*for 16Mhz, if we set more than (0x10000- 5), mcu might not go to sleep for (_period- 0xFFFF)*/
	}
	else if(4>= _period)
	{
		_period= 5;/*for div16, resolution is 488.28us, but minimum time base is 2*(488.28us), but on 4Mhz if we set less than 5, the mcu might not even wakeup. maybe timeout occur even while setting up the clock.*/
	}

	LL_RTC_DisableWriteProtection(RTC);

	LL_RTC_WAKEUP_Disable(RTC);/* Disable wake up timer to modify it */
	while((0U!= _timeout)&& (1!= LL_RTC_IsActiveFlag_WUTW(RTC)))/* Wait until it is allow to modify wake up reload value */
	{
		//TODO: we hang here once !!!
		_timeout-= (1U== LL_SYSTICK_IsActiveCounterFlag())? 1: 0;/*every systick*/
	}
	LL_RTC_WAKEUP_SetAutoReload(RTC, _period);
	LL_RTC_WAKEUP_SetClock(RTC, LL_RTC_WAKEUPCLOCK_DIV_16);
	/* Enable wake up counter and wake up interrupt */
	LL_RTC_WAKEUP_Enable(RTC);
	LL_RTC_EnableIT_WUT(RTC);
	LL_RTC_ClearFlag_WUT(RTC);

	LL_RTC_EnableWriteProtection(RTC);

	ulCurrRequestTimestamp= RTC_GetTick_Milisecond();
}

static void RTCWKUP_RequestAwakeTick(uint32_t _requestMs)
{
	uint64_t ulCurrRequestRemaining= (ulCurrRequest- (RTC_GetTick_Milisecond()- ulCurrRequestTimestamp));

	if((_requestMs< ulCurrRequestRemaining)|| (ulMinPeriod>= ulCurrRequestRemaining))
	{
		ulCurrRequest= _requestMs;

		RTCWKUP_SetMs(ulCurrRequest);
	}
	else
	{
		if((_requestMs- ulCurrRequestRemaining)< ulNextRequest)
		{
			ulNextRequest= (_requestMs- ulCurrRequestRemaining);
		}
	}
}

bool RTCWKUP_IsAwake(SYS_TaskId_t _taskId)
{
	uint64_t _currTick= RTC_GetTick_Milisecond();

	if(_currTick>= (pSYS_TaskInfo[_taskId].sleepTimestamp+ pSYS_TaskInfo[_taskId].sleepPeriod))
	{
		return true;
	}
	else
	{
		RTCWKUP_RequestAwakeTick(pSYS_TaskInfo[_taskId].sleepPeriod- (_currTick- pSYS_TaskInfo[_taskId].sleepTimestamp));
	}

	__IO bool isBroken= false;
	if(pSYS_TaskInfo[_taskId].sleepTimestamp> _currTick)
	{
		isBroken= true;
	}
	return false;
}

void RTCWKUP_Sleep(SYS_TaskId_t _taskId, uint32_t _periodMs)
{
	pSYS_TaskInfo[_taskId].sleepTimestamp= RTC_GetTick_Milisecond();
	pSYS_TaskInfo[_taskId].sleepPeriod= _periodMs;
	(void)RTCWKUP_IsAwake(_taskId); /*call once to initiate sleep*/
}

void RTCWKUP_EventCallback(void)
{
	RTCWKUP_Disable();
	//DBG_Print("ulCurrRequest : %u, ulNextRequest : %u .\r\n", (uint32_t)ulCurrRequest, (uint32_t)ulNextRequest);
	ulCurrRequest= (ulNextRequest!= 0)? ulNextRequest: RTCWKUP_CFG_DEFAULT_NEXT_REQUEST;
	ulNextRequest= RTCWKUP_CFG_DEFAULT_NEXT_REQUEST;
	RTCWKUP_SetMs(ulCurrRequest);
}

void RTCWKUP_Disable(void)
{
	LL_RTC_DisableWriteProtection(RTC);/* needed as RTC registers are write protected */
	LL_RTC_WAKEUP_Disable(RTC);
	LL_RTC_EnableWriteProtection(RTC);
}
