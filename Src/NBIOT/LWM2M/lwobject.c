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

	switch(config.nbiot.lwm2m.lwObj[_index].type)
	{
		case PRACT_ObjType:
			{
				PRACT_Task(&(config.nbiot.lwm2m.lwObj[_index]));
			}
			break;

		case DTMON_ObjType:
			{
				DTMON_Task(&(config.nbiot.lwm2m.lwObj[_index]));
			}
			break;

		default:
			break;
	}

	_index++;
	_index%= MAX_ObjName;
}

uint8_t LWOBJ_TaskState(void)
{

}
