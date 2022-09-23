/*
 * eventdatdelivery.c
 *
 *  Created on: 18 Sep 2022
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwm2m.h"
#include "cbor.h"
#include "lwobject.h"
#include "eventdatadelivery.h"

//#define DBG_Print

/*NOTE:
 * This object is created just to accommodate PUB-GovTech Decada integration,
 * particularly non-real time backflow alarm.
 * Thus writing to resource not supported and object usage is not proper*/

void EDD_RefreshResources(LWOBJ_Obj_t *pLwObj)
{
}

void EDD_NotifyResource(LWOBJ_Obj_t *pLwObj, uint8_t _resourceNo, bool _force)
{
	if((false== _force) && (false== pLwObj->resource[_resourceNo].observe))
	{
		return;
	}
	else
	{
		pLwObj->resource[_resourceNo].notify= true;
	}
}

void EDD_Init(LWOBJ_Obj_t *pLwObj)
{
	BC66LINK_Init();
}

time_t EDD_Task(LWOBJ_Obj_t *pLwObj, time_t _currTime, uint64_t _currMask)
{
	time_t _awakeTime= _currTime+ LWOBJ_CFG_MAX_SLEEP_TIME_S;

	if(true== pLwObj->written)
	{
		pLwObj->written= false;
		/*not support*/
	}

	for(int i= 0; i< MAX_ObjName; i++)
	{
		switch(config.nbiot.lwm2m.lwObj[i].type)
		{
			case DTMON_ObjType:
				{
					switch(config.nbiot.lwm2m.lwObj[i].instance)
					{
						case ALARMS_DtmonInstance:
							break;
						//case BACKFLOW_DtmonInstance:
							break;
					}
				}
				break;
		}
	}

	/*
	 * 1. Check if there is event data from data monitoring object
	 * 2. Notify server*/

	return _awakeTime;
}
