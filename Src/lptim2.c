/*
 * lptim.c
 *
 *  Created on: 16 Dec 2020
 *      Author: muhammad.ahamd@georgekent.net
 */

#include "common.h"
#include "lptim2.h"

static void LPTIM2_SetMinPeriod(void);
static void LPTIM2_SetMs(uint32_t _periodMs);
static void LPTIM2_RequestAwakeTick(uint32_t _requestMs);

__IO static uint64_t ulTickMultiplier= 0;//10518984(10 years of 30secs);
__IO static uint32_t ulMinPeriod= 0;
__IO static uint64_t ulCurrRequest= 0x10000;
__IO static uint64_t ulCurrRequestTimestamp= 0;
__IO static uint64_t ulNextRequest= 0x10000;

void LPTIM2_Init(void)
{
	LL_RCC_SetLPTIMClockSource(LL_RCC_LPTIM2_CLKSOURCE_LSE);

	NVIC_SetPriority(LPTIM2_IRQn, LPTIM2_CFG_NVIC_WKUP_PRIORITY);
	NVIC_EnableIRQ(LPTIM2_IRQn);

	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_LPTIM2); /* Enable the timer peripheral clock */
	LL_LPTIM_EnableIT_CMPM(LPTIM2);
	LL_LPTIM_SetUpdateMode(LPTIM2, LL_LPTIM_UPDATE_MODE_IMMEDIATE);
	LL_LPTIM_SetClockSource(LPTIM2, LL_LPTIM_CLK_SOURCE_INTERNAL);/* Set the source of the clock used by the LPTIM instance */
	LL_LPTIM_SetPrescaler(LPTIM2, LL_LPTIM_PRESCALER_DIV32); /* Set actual prescaler division ratio */
	LL_LPTIM_SetCounterMode(LPTIM2, LL_LPTIM_COUNTER_MODE_INTERNAL);
	LL_LPTIM_Enable(LPTIM2);
	LL_LPTIM_SetAutoReload(LPTIM2, 0xFFFF);
	LL_LPTIM_SetCompare(LPTIM2, 0xFFFF);
	LL_LPTIM_StartCounter(LPTIM2, LL_LPTIM_OPERATING_MODE_CONTINUOUS);

	LPTIM2_SetMinPeriod();
}

uint64_t LPTIM2_GetTick(void)
{
	uint64_t _tick= LL_LPTIM_GetCounter(LPTIM2)+ (0x10000UL* ulTickMultiplier);
	_tick= (_tick* (32* 1000UL))/ 32768UL; /*scale to milisecond*/
	return _tick;
}

static void LPTIM2_SetMinPeriod(void)
{
	ulMinPeriod= LL_LPTIM_GetCounter(LPTIM2);
	ulCurrRequest= 0x1000UL;
	LPTIM2_RequestAwakeTick(ulCurrRequest- 1);/*dummy request to activate the function call*/
	ulMinPeriod= LL_LPTIM_GetCounter(LPTIM2)- ulMinPeriod;
	ulMinPeriod= (LPTIM2_CFG_MIN_PERIOD>= ulMinPeriod)? LPTIM2_CFG_MIN_PERIOD: ulMinPeriod;
}

static void LPTIM2_SetMs(uint32_t _periodMs)
{
	uint64_t _period= ((_periodMs* 32768UL)/ (32* 1000UL))- 1;
	//_period= (0xFFFF< _period)? (LL_LPTIM_GetCounter(LPTIM2)+ 0xFFFF): _period;
	if(0xFFFF< _period)
	{
		_period= 0xFFFF;
	}
	_period= (_period< ulMinPeriod)? ulMinPeriod: _period;

	_period= 0xFFFF& (_period+ LL_LPTIM_GetCounter(LPTIM2));
	LL_LPTIM_SetCompare(LPTIM2, _period);
	ulCurrRequestTimestamp= LPTIM2_GetTick();
}

static void LPTIM2_RequestAwakeTick(uint32_t _requestMs)
{
	//_requestMs= (_requestMs> 0x10000)? 0x10000: _requestMs;
	uint64_t ulCurrRequestRemaining= (ulCurrRequest- (LPTIM2_GetTick()- ulCurrRequestTimestamp));

	if((_requestMs< ulCurrRequestRemaining)|| (ulMinPeriod>= ulCurrRequestRemaining))
	{
		ulCurrRequest= _requestMs;

		LPTIM2_SetMs(ulCurrRequest);
	}
	else
	{
		if((_requestMs- ulCurrRequestRemaining)< ulNextRequest)
		{
			ulNextRequest= (_requestMs- ulCurrRequestRemaining);
		}
	}
}

bool LPTIM2_IsAwake(MGT_TaskIDTypeDef _taskId)
{
	uint64_t _currTick= LPTIM2_GetTick();

	if(_currTick>= (pMGT_TaskInfo[_taskId].sleepTimestamp+ pMGT_TaskInfo[_taskId].sleepPeriod))
	{
		return true;
	}
	else
	{
		LPTIM2_RequestAwakeTick(pMGT_TaskInfo[_taskId].sleepPeriod- (_currTick- pMGT_TaskInfo[_taskId].sleepTimestamp));
	}
	return false;
}

void LPTIM2_Sleep(MGT_TaskIDTypeDef _taskId, uint32_t _periodMs)
{
	pMGT_TaskInfo[_taskId].sleepTimestamp= LPTIM2_GetTick();
	pMGT_TaskInfo[_taskId].sleepPeriod= _periodMs;
	(void)LPTIM2_IsAwake(_taskId); /*call once to initiate sleep*/
}

void LPTIM2_ARRM_EventCallback(void)
{
	ulTickMultiplier++;
	//DBG_Print("ulTickMultiplier : %u .\r\n", ulTickMultiplier);
}

void LPTIM2_CMPM_EventCallback(void)
{
	//DBG_Print("ulCurrRequest : %u, ulNextRequest : %u .\r\n", (uint32_t)ulCurrRequest, (uint32_t)ulNextRequest);
	ulCurrRequest= ulNextRequest;
	ulNextRequest= LPTIM2_CFG_DEFAULT_NEXT_REQUEST;
	LPTIM2_SetMs(ulCurrRequest);
}
