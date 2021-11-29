/*
 * sewcobject.c
 *
 *  Created on: 9 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwobject.h"
#include "sensor.h"

LWOBJ_ValueType_t LWOBJ_ExecuteResource(LWOBJ_Obj_t *pLwObj, uint16_t _resourceId)
{
	switch(pLwObj->type)
	{
		case PRACT_ObjType:
		{

		}
		break;

		case DTMON_ObjType:
		{

		}
		break;

		default:
			break;
	}
}

void LWOBJ_Init(void)
{
	for(int i= 0; i< MAX_ObjName; i++)
	{
		switch(config.nbiot.lwm2m.lwObj[i].type)
		{
			case PRACT_ObjType:
				{
					PRACT_Init(&(config.nbiot.lwm2m.lwObj[i]));
				}
				break;

			case DTMON_ObjType:
				{
					DTMON_Init(&(config.nbiot.lwm2m.lwObj[i]));
				}
				break;

		}
	}
}

void LWOBJ_Task(void)
{
	static int _index= 0;
	uint32_t sleepTime= 0;

	if(true== SYS_IsAwake(NBIOT_LWM2M_TaskId))
	{
		__IO uint64_t _currMask= RTC_DateTime_GetBCDMask();
		__IO int64_t _currTime= SYS_GetTimestamp_s();

		for(_index= 0; _index< MAX_ObjName; _index++)
		switch(config.nbiot.lwm2m.lwObj[_index].type)
		{
			case PRACT_ObjType:
				{
					PRACT_Task(&(config.nbiot.lwm2m.lwObj[_index]), _currTime, _currMask);
				}
				break;

			case DTMON_ObjType:
				{
					sleepTime= DTMON_Task(&(config.nbiot.lwm2m.lwObj[_index]), _currTime, _currMask);
				}
				break;

			default:
				break;
		}

		SYS_Sleep(NBIOT_LWM2M_TaskId, sleepTime*1000);
		DBG_Print("NBIOT_LWM2M sleep: %d. \r\n", sleepTime* 1000);
	}
	_index++;
	_index%= MAX_ObjName;
}

uint8_t LWOBJ_TaskState(void)
{

}
