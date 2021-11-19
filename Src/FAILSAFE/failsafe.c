/*
 * failsafe.c
 *
 *  Created on: 19 Nov 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "failsafe.h"

void HAL_SYSTICK_Callback(void) /*we use systick to detect software hang*/
{
	if(config.failsafe.WDTTimeout_ms== (++(config.failsafe.rteWDTCounter)))
	{
		SYS_ExecuteRequest(SOFT_REBOOT_SysRequest);
	}
}

void FAILSAFE_ResetWDT(void)
{
	config.failsafe.rteWDTCounter= 0;
}

void FAILSAFE_TLVRequest(TLV_t *_tlv)
{
	_tlv->rv[0]= SUCCESS;
	_tlv->rl= 1;

	switch(_tlv->t)
	{

		default:
			_tlv->rv[0]= ERROR;
			break;
	}
}

void FAILSAFE_Init(void)
{
}

void FAILSAFE_Task(void)
{
	/*do a periodic config store here*/
}

uint8_t FAILSAFE_TaskState(void)
{
	return SLEEP_TaskState;
}
