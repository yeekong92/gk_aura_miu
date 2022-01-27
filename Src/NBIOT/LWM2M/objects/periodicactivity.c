/*
 * periodicactivity.c
 *
 *  Created on: 28 Oct 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "lwm2m.h"
#include "cbor.h"
#include "lwobject.h"
#include "sensor.h"
#include "periodicactivity.h"

void PRACT_DecodeSettings(char *_stringResource, PRACT_Settings_t * _settings)
{
	if(NULL!= strstr(_stringResource, "-m3"))
	{
		_settings->mtrReadingType= M3_MeterReadingType;
	}
	else if(NULL!= strstr(_stringResource, "-pulser"))
	{
		_settings->mtrReadingType= PULSER_COUNT_MeterReadingType;
	}
	else
	{
		_settings->mtrReadingType= LITER_MeterReadingType;
	}
}

float PRACT_RunActivity(LWOBJ_Obj_t *pLwObj)
{
	float _record= -1;
	switch(pLwObj->instance)
	{
		case METER_READING_PractInstance:
			_record= PULSER_Value_Get()/ 1.0;/*convert to float*/
			break;
		case BATTERY_LEVEL_PractInstance:
			_record= SENSOR_GetValue(VCELL_Sensor);
			break;
		case NETWORK_STATUS_PractInstance:
			_record= SENSOR_GetValue(VCELL_Sensor);
			break;
		case RESERVE_STATUS_PractInstance:
			_record= SENSOR_GetValue(VCELL_Sensor);
		default:
			break;
	}
	return _record;
}

void PRACT_StopActivity(LWOBJ_Obj_t *pLwObj)
{
}

void PRACT_RefreshResources(LWOBJ_Obj_t *pLwObj)
{
	PRACT_DecodeSettings(pLwObj->resource[SETTINGS_PractResource].value.string, &(pLwObj->rte.prAct.settings));
	pLwObj->rte.prAct.startMask= OBJUTIL_Mask_Decode(pLwObj->resource[START_MASK_PractResource].value.string);
	pLwObj->rte.prAct.recordDispatchStartMask= OBJUTIL_Mask_Decode(pLwObj->resource[RECORD_DISPATCH_START_MASK_PractResource].value.string);

	if(WAIT_START_PractRunState< pLwObj->rte.prAct.runState)
	{
		/*already running, we need to adjust next run time*/
		pLwObj->rte.prAct.nextRunTime= OBJUTIL_ComputeNextTime(SYS_GetTimestamp_s(), pLwObj->rte.prAct.startTime, pLwObj->resource[PERIODIC_INTERVAL_PractResource].value.integer);
		DBG_Print("prAct.nextRunTime: %s\r\n", asctime(localtime(&(pLwObj->rte.prAct.nextRunTime))));
	}
	else
	{
		/*re-start*/
		pLwObj->rte.prAct.runState= STOPPED_PractRunState;
	}

	if(WAIT_START_PractDispatchState< pLwObj->rte.prAct.dispatchState)
	{
		/*already running, we need to adjust next dispatch time*/
		pLwObj->rte.prAct.nextRecordDistpatchTime= OBJUTIL_ComputeNextTime(SYS_GetTimestamp_s(), pLwObj->rte.prAct.recordDistpatchStartTime, pLwObj->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer);
		DBG_Print("prAct.nextRecordDistpatchTime: %s\r\n", asctime(localtime(&(pLwObj->rte.prAct.nextRecordDistpatchTime))));
	}
	else
	{
		/*re-start*/
		pLwObj->rte.prAct.dispatchState= STOPPED_PractDispatchState;
	}

}

void PRACT_NotifyResource(LWOBJ_Obj_t *pLwObj, uint8_t _resourceNo, bool _force)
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

void PRACT_Init(LWOBJ_Obj_t *pLwObj)
{
	int i= pLwObj->instance;

	for(int i= 0; i< pLwObj->resourceCount; i++)
	{
		pLwObj->resource[i].observe= false;
	}

	/*read only*/
	pLwObj->resource[NAME_PractResource].value.string= (char *)PRACT_TEXT[i][0];
	pLwObj->resource[NAME_PractResource].valueLen= strlen(PRACT_TEXT[i][0]);
	pLwObj->resource[DESC_PractResource].value.string= (char *)PRACT_TEXT[i][1];
	pLwObj->resource[DESC_PractResource].valueLen= strlen(PRACT_TEXT[i][1]);
	/*read write*/
	pLwObj->resource[SETTINGS_PractResource].value.string= pLwObj->placeHolder.prAct.settings;
	pLwObj->resource[SETTINGS_PractResource].valueLen= strlen(pLwObj->placeHolder.prAct.settings);
	pLwObj->resource[SETTINGS_PractResource].valueMaxLen= PRACT_CFG_SETTINGS_RESOURCE_MAX_LEN;
	pLwObj->resource[START_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.startMask;
	pLwObj->resource[START_MASK_PractResource].valueLen= strlen(pLwObj->placeHolder.prAct.startMask);
	pLwObj->resource[START_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;
	pLwObj->resource[RECORD_DISPATCH_START_MASK_PractResource].value.string= pLwObj->placeHolder.prAct.recordDispatchStartMask;
	pLwObj->resource[RECORD_DISPATCH_START_MASK_PractResource].valueLen= strlen(pLwObj->placeHolder.prAct.recordDispatchStartMask);
	pLwObj->resource[RECORD_DISPATCH_START_MASK_PractResource].valueMaxLen= PRACT_CFG_MASK_RESOURCE_LEN;

	PRACT_RefreshResources(pLwObj);
}

time_t PRACT_Task(LWOBJ_Obj_t *pLwObj, time_t _currTime, uint64_t _currMask)
{
	time_t _sleepTime= OBJUTIL_CFG_MAX_SLEEP_TIME_S;

	if(true== pLwObj->written)
	{
		pLwObj->written= false;
		PRACT_RefreshResources(pLwObj);
	}

	switch(pLwObj->rte.prAct.runState)
	{
		case STOPPED_PractRunState:
			pLwObj->rte.prAct.startTime= OBJUTIL_Mask_GetMatchedTime(_currTime, _currMask, pLwObj->rte.prAct.startMask);
			pLwObj->rte.prAct.runState= WAIT_START_PractRunState;
			DBG_Print("prAct.startTime: %s\r\n", asctime(localtime(&(pLwObj->rte.prAct.startTime))));

		case WAIT_START_PractRunState:
			if(_currTime< pLwObj->rte.prAct.startTime)
			{
				_sleepTime=	OBJUTIL_GetSmallerTime(_sleepTime, _currTime, pLwObj->rte.prAct.startTime);
				break;
			}
			pLwObj->rte.prAct.nextRunTime= pLwObj->rte.prAct.startTime;
			pLwObj->rte.prAct.stopTime= pLwObj->rte.prAct.startTime+ pLwObj->resource[RUN_PERIOD_PractResource].value.integer;
			pLwObj->rte.prAct.runState= STARTED_PractRunState;

		case STARTED_PractRunState:
			if(_currTime>= pLwObj->rte.prAct.nextRunTime)
			{
				pLwObj->rte.prAct.nextRunTime= OBJUTIL_ComputeNextTime(_currTime, pLwObj->rte.prAct.startTime, pLwObj->resource[PERIODIC_INTERVAL_PractResource].value.integer);
				DBG_Print("PrAct Run.\r\n");

				/*append record*/
				PRACT_Record_t _record= {pLwObj->resource[RECORD_HEAD_PractResource].value.integer, (uint32_t) SYS_GetTimestamp_s(), PRACT_RunActivity(pLwObj)};
				LOGGER_WriteSync(&(pLwObj->rte.prAct.log), (void *)&_record);
				pLwObj->resource[RECORD_HEAD_PractResource].value.integer++;
				//PRACT_NotifyResource(pLwObj, RECORD_PractResource, false);
				PRACT_NotifyResource(pLwObj, RECORD_HEAD_PractResource, false);

				uint32_t _diff= pLwObj->resource[RECORD_HEAD_PractResource].value.integer- pLwObj->resource[RECORD_TAIL_PractResource].value.integer;
				if(PRACT_CFG_RECORD_RESOURCE_MAX_COUNT< _diff)
				{
					pLwObj->resource[RECORD_TAIL_PractResource].value.integer++;
					PRACT_NotifyResource(pLwObj, RECORD_TAIL_PractResource, false);

					if(pLwObj->resource[RECORD_READ_PractResource].value.integer< pLwObj->resource[RECORD_TAIL_PractResource].value.integer)
					{
						pLwObj->resource[RECORD_READ_PractResource].value.integer= pLwObj->resource[RECORD_TAIL_PractResource].value.integer;
						PRACT_NotifyResource(pLwObj, RECORD_READ_PractResource, false);
					}
				}
			}
			_sleepTime= OBJUTIL_GetSmallerTime(_sleepTime, _currTime, pLwObj->rte.prAct.nextRunTime);


			if(_currTime>= pLwObj->rte.prAct.stopTime)
			{
				DBG_Print("PrAct Stop. \r\n");
				PRACT_StopActivity(pLwObj);
				pLwObj->rte.prAct.runState= STOPPED_PractRunState;
				_sleepTime= OBJUTIL_CFG_MIN_SLEEP_TIME_S;/*to immediately start next cycle to check for start condition*/
			}
			_sleepTime= OBJUTIL_GetSmallerTime(_sleepTime, _currTime, pLwObj->rte.prAct.stopTime);
			break;

		default:
			break;
	}

	switch(pLwObj->rte.prAct.dispatchState)
	{
		case STOPPED_PractDispatchState:
			pLwObj->rte.prAct.recordDistpatchStartTime= OBJUTIL_Mask_GetMatchedTime(_currTime, _currMask, pLwObj->rte.prAct.recordDispatchStartMask);
			pLwObj->rte.prAct.dispatchState= WAIT_START_PractDispatchState;
			DBG_Print("prAct.startTime: %s\r\n", asctime(localtime(&(pLwObj->rte.prAct.startTime))));

		case WAIT_START_PractDispatchState:
			if(_currTime< pLwObj->rte.prAct.recordDistpatchStartTime)
			{
				_sleepTime=	OBJUTIL_GetSmallerTime(_sleepTime, _currTime, pLwObj->rte.prAct.recordDistpatchStartTime);
				break;
			}
			pLwObj->rte.prAct.nextRecordDistpatchTime= pLwObj->rte.prAct.recordDistpatchStartTime;
			pLwObj->rte.prAct.dispatchState= STARTED_PractDispatchState;

		case STARTED_PractDispatchState:
			if(_currTime>= pLwObj->rte.prAct.nextRecordDistpatchTime)
			{
				pLwObj->rte.prAct.nextRecordDistpatchTime= OBJUTIL_ComputeNextTime(_currTime, pLwObj->rte.prAct.recordDistpatchStartTime, pLwObj->resource[RECORD_DISPATCH_PERIODIC_INTERVAL_PractResource].value.integer);
				DBG_Print("PrAct Dispatch. Next: %s\r\n",asctime(localtime(&(pLwObj->rte.prAct.nextRunTime))));

				PRACT_NotifyResource(pLwObj, RECORD_PractResource, false);
			}
			_sleepTime=	OBJUTIL_GetSmallerTime(_sleepTime, _currTime, pLwObj->rte.prAct.nextRecordDistpatchTime);

			break;

		default:
			break;
	}

	return _sleepTime;
}


