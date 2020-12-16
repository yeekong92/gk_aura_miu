/*
 * lptim.c
 *
 *  Created on: 16 Dec 2020
 *      Author: muhammad.ahamd@georgekent.net
 */

#include "lptim2.h"
#include "utili.h"

__IO static uint32_t ulCurrTick= 0;
__IO static uint32_t ulCurrRequest= 0x10000;
__IO static uint32_t ulNextRequest= 0x10000;
LPTIM2_TaskSleepInfoTypeDef pTaskSleepInfo[MAX_TASKID];

void LPTIM2_Init(void)
{
	LL_RCC_SetLPTIMClockSource(LL_RCC_LPTIM1_CLKSOURCE_LSE);

	NVIC_SetPriority(LPTIM2_IRQn, LPTIM2_CFG_NVIC_WKUP_PRIORITY);
	NVIC_EnableIRQ(LPTIM2_IRQn);

	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_LPTIM2); /* Enable the timer peripheral clock */
	//LL_LPTIM_EnableIT_CMPM(LPTIM2);
	LL_LPTIM_SetUpdateMode(LPTIM2, LL_LPTIM_UPDATE_MODE_IMMEDIATE);
	LL_LPTIM_SetClockSource(LPTIM2, LL_LPTIM_CLK_SOURCE_INTERNAL);/* Set the source of the clock used by the LPTIM instance */
	LL_LPTIM_SetPrescaler(LPTIM2, LL_LPTIM_PRESCALER_DIV16); /* Set actual prescaler division ratio */
	//LL_LPTIM_SetCounterMode(LPTIM2, LL_LPTIM_COUNTER_MODE_INTERNAL);
	LL_LPTIM_Enable(LPTIM2);
	//LL_LPTIM_SetCompare(LPTIM2, 0xF000);
	LL_LPTIM_StartCounter(LPTIM2, LL_LPTIM_OPERATING_MODE_CONTINUOUS);
}

void LPTIM2_SetMs(uint32_t _periodMs)
{
	//LL_LPTIM_SetCompare(LPTIM2, LL_LPTIM_GetCounter(LPTIM2)+ (0xFFFF& (((_periodMs* 32768)/ (16* 1000))- 1)));
}

void LPTIM2_RequestAwakeTick(uint32_t _requestMs)
{
	if(_requestMs< ulCurrRequest)
	{
		ulCurrRequest= _requestMs;

		LPTIM2_SetMs(ulCurrRequest);
	}
	else
	{
		if((_requestMs- ulCurrRequest)< ulNextRequest)
		{
			ulNextRequest= (_requestMs- ulCurrRequest);
		}
	}
}

uint32_t LPTIM2_GetCurrentTick(void)
{
	return LL_LPTIM_GetCounter(LPTIM2);
}

bool LPTIM2_IsAwake(TaskID_TypeDef _taskId)
{
	uint32_t _currTick= LPTIM2_GetCurrentTick();

	if(_currTick>= pTaskSleepInfo[_taskId].sleepTimestamp)
	{
		return true;
	}
	else
	{
		LPTIM2_RequestAwakeTick(pTaskSleepInfo[_taskId].sleepPeriod- (_currTick- pTaskSleepInfo[_taskId].sleepTimestamp));
	}
	return false;
}

void LPTIM2_Sleep(TaskID_TypeDef _taskId, uint32_t _periodMs)
{
	pTaskSleepInfo[_taskId].sleepTimestamp= LPTIM2_GetCurrentTick();
	pTaskSleepInfo[_taskId].sleepPeriod= _periodMs;
	(void)LPTIM2_IsAwake(_taskId); /*call once to initiate sleep*/
}

void LPTIM2_EventCallback(void)
{
	ulCurrTick+= ulCurrRequest;
	ulCurrRequest= ulNextRequest;
	ulNextRequest= 0x10000;
	LPTIM2_SetMs(ulCurrRequest);
}
